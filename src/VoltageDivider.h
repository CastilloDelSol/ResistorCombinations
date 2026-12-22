#ifndef RESISTOR_VOLTAGE_DIVIDER_H
#define RESISTOR_VOLTAGE_DIVIDER_H

#include "ESeries.h"
#include <cstddef>
#include <cmath>
#include <limits>

namespace resistor {

// R1: input, R2: bias, R3: ground. Absent branches are represented by 0 ohm
// in the result only (meaning NOT fitted / open circuit, never a short).
enum class DividerTopology : unsigned char {
    Standard, BiasedTwo, BiasedThree, Differential, Auto
};

inline const char* dividerTopologyToString(DividerTopology t) {
    switch(t) {
        case DividerTopology::Standard:return "Standard";
        case DividerTopology::BiasedTwo:return "BiasedTwo";
        case DividerTopology::BiasedThree:return "BiasedThree";
        case DividerTopology::Differential:return "Differential";
        case DividerTopology::Auto:return "Auto";
    }
    return "?";
}

struct VoltageDividerOptions {
    double uMeasMin=0.0;
    double uMeasMax=0.0;
    double uAdcMin=0.0; // desired measurement voltage lower limit
    double uAdcMax=0.0; // desired measurement voltage upper limit
    double uAdcPinMin=0.0; // physical analog-pin voltage limits
    double uAdcPinMax=3.3;
    double uBias=0.0; // external low-impedance bias; 0 means no bias branch
    double uRef=0.0;  // fixed AIN- potential, differential mode only
    double resistorTolerance=1.0; // percent; independent corners per resistor
    double biasTolerance=0.0;     // percent
    double refTolerance=0.0;      // percent, differential mode only
    double resistorMin=100.0;
    double resistorMax=100000.0;
    double rTheveninMax=10000.0; // output impedance before ADC load
    double rInputMin=0.0;      // optional incremental input impedance
    double rAdcInput=std::numeric_limits<double>::infinity(); // static ADC load to AIN-
    double iInputMax=.001; // absolute current into R1, A
    double iBiasMax=.001;  // absolute current into R2, A
    double iRefMax=std::numeric_limits<double>::infinity(); // static ADC load current, A
    double resistorPowerMax=.25; // per-resistor derated rating, W
    ESeries series=ESeries::E96;
    DividerTopology topology=DividerTopology::Auto;
    // Differential uses same passive circuits with a fixed AIN- potential.
    DividerTopology differentialCircuit=DividerTopology::Auto;
};

struct VoltageDividerResult {
    DividerTopology circuit=DividerTopology::Standard;
    bool differential=false;
    double r1=0,r2=0,r3=0;
    double gain=0,offset=0; // Uadc = gain*Umeas + offset (difference if differential)
    double gainMin=0,gainMax=0;
    double adcLow=0,adcHigh=0; // nominal at two input endpoints
    double adcLowMin=0,adcLowMax=0,adcHighMin=0,adcHighMax=0;
    double adcPinWorstMin=0,adcPinWorstMax=0; // both pins if differential
    double utilizationPercent=0; // guaranteed minimum gain * input span / allowed ADC span
    double centerErrorV=0; // absolute nominal center error
    double rThevenin=0,rTheveninWorstMax=0;
    double rInput=0,rInputWorstMin=0;
    double iInputWorstA=0,iBiasWorstA=0,iRefWorstA=0;
    double powerR1W=0,powerR2W=0,powerR3W=0; // nominal maximum over input endpoints
    double powerR1BoundW=0,powerR2BoundW=0,powerR3BoundW=0; // conservative worst-case bounds
};

enum class DividerStatus : unsigned char { Ok, InvalidOptions, NoSolution };
inline const char* dividerStatusToString(DividerStatus s) {
    switch(s) {
        case DividerStatus::Ok:return "Ok";
        case DividerStatus::InvalidOptions:return "InvalidOptions";
        case DividerStatus::NoSolution:return "NoSolution";
    }
    return "?";
}
struct VoltageDividerSearchResult {
    DividerStatus status;
    std::size_t count;
    std::uint64_t intervals; // analytic interval evaluations, not all combinations
    std::uint64_t evaluated; // complete corner evaluations while searching (excludes output)
    explicit operator bool() const {return status==DividerStatus::Ok;}
};

// SafeFit only: rank by guaranteed span, then nominal centering, then
// nominal input impedance, then deterministic circuit/resistor order.
// No heap, recursion or STL containers. Workspace proportional only to N.
class VoltageDivider {
    static double low(double a,double b) {return a<b?a:b;}
    static double high(double a,double b) {return a>b?a:b;}
    static double infinity() {return std::numeric_limits<double>::infinity();}
    static bool finite(double a) {return std::isfinite(a);}
    static bool positiveLimit(double a) {return a>0&&!std::isnan(a);}
    static bool percent(double a) {return finite(a)&&a>=0&&a<100;}
    static double conductance(double r) {return r>0?1/r:0;}
    static bool diff(const VoltageDividerOptions& o) {return o.topology==DividerTopology::Differential;}
    static double refNominal(const VoltageDividerOptions& o) {return diff(o)?o.uRef:0;}
    static double adcG(const VoltageDividerOptions& o) {return finite(o.rAdcInput)?1/o.rAdcInput:0;}
    static double endpoint(double nominal,double tol,unsigned side) {
        const double delta=std::fabs(nominal)*(tol/100);
        return side?nominal+delta:nominal-delta;
    }
    static bool allowedCircuit(const VoltageDividerOptions& o,DividerTopology c) {
        if(c!=DividerTopology::Standard&&c!=DividerTopology::BiasedTwo&&c!=DividerTopology::BiasedThree)
            return false;
        if(c!=DividerTopology::Standard&&o.uBias==0) return false;
        const DividerTopology selected=diff(o)?o.differentialCircuit:o.topology;
        return selected==DividerTopology::Auto||selected==c;
    }

    static bool valid(const VoltageDividerOptions& o,const ESeriesRange& range) {
        // The supported source ranges are static, not hardware absolute maxima.
        if(!range.valid() ||
           !finite(o.uMeasMin)||!finite(o.uMeasMax)||o.uMeasMin>=o.uMeasMax ||
           !finite(o.uAdcMin)||!finite(o.uAdcMax)||o.uAdcMin>=o.uAdcMax ||
           !finite(o.uAdcPinMin)||!finite(o.uAdcPinMax)||o.uAdcPinMin>=o.uAdcPinMax ||
           !finite(o.uBias)||!finite(o.uRef) ||
           !percent(o.resistorTolerance)||!percent(o.biasTolerance)||!percent(o.refTolerance) ||
           !positiveLimit(o.rTheveninMax)||!finite(o.rInputMin)||o.rInputMin<0 ||
           !positiveLimit(o.rAdcInput)||!positiveLimit(o.iInputMax)||!positiveLimit(o.iBiasMax)||
           !positiveLimit(o.iRefMax)||!positiveLimit(o.resistorPowerMax)||
           !finite(o.uMeasMax-o.uMeasMin)||!finite(o.uAdcMax-o.uAdcMin)||
           !finite(endpoint(o.uBias,o.biasTolerance,0))||!finite(endpoint(o.uBias,o.biasTolerance,1))) return false;
        switch(o.topology) {
            case DividerTopology::Standard:break;
            case DividerTopology::BiasedTwo:
            case DividerTopology::BiasedThree:if(o.uBias==0)return false;break;
            case DividerTopology::Auto:break;
            case DividerTopology::Differential:
                if(o.differentialCircuit!=DividerTopology::Auto&&
                   o.differentialCircuit!=DividerTopology::Standard&&
                   o.differentialCircuit!=DividerTopology::BiasedTwo&&
                   o.differentialCircuit!=DividerTopology::BiasedThree)return false;
                if(o.differentialCircuit!=DividerTopology::Auto&&
                   o.differentialCircuit!=DividerTopology::Standard&&o.uBias==0)return false;
                if(!finite(endpoint(o.uRef,o.refTolerance,0))||!finite(endpoint(o.uRef,o.refTolerance,1)))return false;
                break;
            default:return false;
        }
        return true;
    }

    struct Interval {
        double lo,hi; // nominal conductance q = 1/R of variable branch
        bool ok;
        void impose(double a,double b) { // a+b*q >= 0
            if(!ok)return;
            if(!finite(a)||!finite(b)){ok=false;return;}
            if(b==0) {if(a<0)ok=false;return;}
            const double q=-a/b;
            if(std::isnan(q)){ok=false;return;}
            if(!finite(q)) {
                if((b>0&&q>0)||(b<0&&q<0))ok=false;
                return;
            }
            // Widen the analytical bound slightly. Full corner validation
            // below is strict; this padding never admits unsafe results.
            const double pad=64*std::numeric_limits<double>::epsilon()*
                             high(std::fabs(q),lo);
            if(b>0)lo=high(lo,q-pad);else hi=low(hi,q+pad);
            if(lo>hi)ok=false;
        }
    };

    // Apply linear inequalities for one set of tolerances and one endpoint:
    // Vplus = (n0 + uVar*k*q) / (d0+k*q).
    static void voltageBounds(Interval& q,double n0,double d0,double uVar,double k,
                              double minimum,double maximum) {
        if(minimum>maximum){q.ok=false;return;}
        q.impose(n0-minimum*d0,k*(uVar-minimum));
        q.impose(maximum*d0-n0,k*(maximum-uVar));
    }

    static void endpointBounds(Interval& q,const VoltageDividerOptions& o,
                               double g1,double gFixedBias,double k,bool varBias,
                               double u,double bias,double ref,double ga) {
        const double n0=g1*u+gFixedBias*bias+ga*ref;
        const double d0=g1+gFixedBias+ga;
        const double uVar=varBias?bias:0;
        double l=high(o.uAdcPinMin,o.uAdcMin+ref);
        double h=low(o.uAdcPinMax,o.uAdcMax+ref);
        if(finite(o.iInputMax)) {
            const double du=o.iInputMax/g1;
            l=high(l,u-du);h=low(h,u+du);
        }
        if(gFixedBias>0&&finite(o.iBiasMax)) {
            const double du=o.iBiasMax/gFixedBias;
            l=high(l,bias-du);h=low(h,bias+du);
        }
        if(ga>0&&finite(o.iRefMax)) {
            const double du=o.iRefMax/ga;
            l=high(l,ref-du);h=low(h,ref+du);
        }
        voltageBounds(q,n0,d0,uVar,k,l,h);
        if(varBias&&finite(o.iBiasMax)) {
            // |I_bias| = k*q*|bias*d0-n0|/(d0+k*q)
            q.impose(o.iBiasMax*d0,k*(o.iBiasMax-std::fabs(bias*d0-n0)));
        }
    }

    static Interval feasibleInterval(const VoltageDividerOptions& o,const ESeriesRange& range,
                                     DividerTopology c,double r1,double fixedR2) {
        Interval q={1/range.value(range.size()-1),1/range.value(0),true};
        const bool varBias=c==DividerTopology::BiasedTwo;
        const bool usesBias=c!=DividerTopology::Standard;
        const double t=o.resistorTolerance/100;
        const double ga=adcG(o),g1=1/r1,g2=conductance(fixedR2);
        // Rth greatest when all actual resistances are high; Rin smallest when low.
        if(finite(o.rTheveninMax))
            q.impose(g1+g2-(1+t)/o.rTheveninMax,1);
        const double r1low=r1*(1-t);
        if(o.rInputMin>r1low)
            q.impose((1-t)*(1/(o.rInputMin-r1low)-ga)-g2,-1);
        const double ref=refNominal(o);
        if(diff(o)&&(endpoint(ref,o.refTolerance,0)<o.uAdcPinMin||
                     endpoint(ref,o.refTolerance,1)>o.uAdcPinMax)){q.ok=false;return q;}
        // Nominal bounds first: very cheap rejection for implausible pairs.
        for(unsigned input=0;input<2&&q.ok;++input)
            endpointBounds(q,o,g1,g2,1,varBias,input?o.uMeasMax:o.uMeasMin,o.uBias,ref,ga);
        if(!q.ok)return q;

        const unsigned nr=t>0?2:1;
        const unsigned nb=usesBias&&o.biasTolerance>0?2:1;
        const unsigned nn=diff(o)&&o.refTolerance>0?2:1;
        for(unsigned i=0;i<nr&&q.ok;++i)
        for(unsigned j=0;j<(fixedR2>0?nr:1)&&q.ok;++j)
        for(unsigned k=0;k<nr&&q.ok;++k) {
            const double a=g1/(i?1+t:1-t),b=g2/(j?1+t:1-t),scale=1/(k?1+t:1-t);
            for(unsigned v=0;v<nb&&q.ok;++v)
            for(unsigned n=0;n<nn&&q.ok;++n) {
                const double bias=endpoint(o.uBias,usesBias?o.biasTolerance:0,v);
                const double vr=endpoint(ref,diff(o)?o.refTolerance:0,n);
                endpointBounds(q,o,a,b,scale,varBias,o.uMeasMin,bias,vr,ga);
                if(q.ok)endpointBounds(q,o,a,b,scale,varBias,o.uMeasMax,bias,vr,ga);
            }
        }
        return q;
    }

    // Complete static DC evaluation. Every voltage, gain, source current
    // and impedance extremum is obtained from the appropriate corners.
    // Power is bounded conservatively using max branch voltage/min R.
    static bool evaluateCore(const VoltageDividerOptions& o,DividerTopology c,
                             double r1,double r2,double r3,VoltageDividerResult& out) {
        out=VoltageDividerResult();
        out.circuit=c;out.differential=diff(o);out.r1=r1;out.r2=r2;out.r3=r3;
        const double t=o.resistorTolerance/100;
        const double g1=1/r1,g2=conductance(r2),g3=conductance(r3),ga=adcG(o);
        const double ref=refNominal(o),bias=o.uBias;
        const double den=g1+g2+g3+ga;
        out.gain=g1/den;
        // For differential ADC reading, subtract AIN- after calculating AIN+.
        out.offset=(g2*bias+ga*ref)/den-ref;
        out.adcLow=out.gain*o.uMeasMin+out.offset;
        out.adcHigh=out.gain*o.uMeasMax+out.offset;
        out.gainMin=(g1/(1+t))/(g1/(1+t)+(g2+g3)/(1-t)+ga);
        out.gainMax=(g1/(1-t))/(g1/(1-t)+(g2+g3)/(1+t)+ga);
        out.utilizationPercent=100*out.gainMin*((o.uMeasMax-o.uMeasMin)/(o.uAdcMax-o.uAdcMin));
        out.centerErrorV=std::fabs((out.adcLow*.5+out.adcHigh*.5)-(o.uAdcMin*.5+o.uAdcMax*.5));
        out.rThevenin=1/(g1+g2+g3);
        out.rTheveninWorstMax=(1+t)*out.rThevenin;
        out.rInput=r1+1/(g2+g3+ga);
        out.rInputWorstMin=r1*(1-t)+1/((g2+g3)/(1-t)+ga);
        if(!finite(out.rInput)||!finite(out.rThevenin)||!finite(out.gainMin)||
           !finite(out.centerErrorV)||out.rTheveninWorstMax>o.rTheveninMax||
           out.rInputWorstMin<o.rInputMin)return false;
        // Nominal power for each branch, at both ends of measurement span.
        for(unsigned i=0;i<2;++i) {
            const double u=i?o.uMeasMax:o.uMeasMin;
            const double pin=(g1*u+g2*bias+ga*ref)/den;
            const double d1=u-pin,d2=bias-pin;
            out.powerR1W=high(out.powerR1W,d1*d1*g1);
            if(r2>0)out.powerR2W=high(out.powerR2W,d2*d2*g2);
            if(r3>0)out.powerR3W=high(out.powerR3W,pin*pin*g3);
        }

        out.adcLowMin=out.adcHighMin=out.adcPinWorstMin=infinity();
        out.adcLowMax=out.adcHighMax=out.adcPinWorstMax=-infinity();
        double d1max=0,d2max=0,d3max=0;
        const unsigned nr=t>0?2:1, nb=r2>0&&o.biasTolerance>0?2:1;
        const unsigned nn=diff(o)&&o.refTolerance>0?2:1;
        for(unsigned i=0;i<nr;++i)
        for(unsigned j=0;j<(r2>0?nr:1);++j)
        for(unsigned k=0;k<(r3>0?nr:1);++k) {
            const double a=g1/(i?1+t:1-t),b=g2/(j?1+t:1-t),d=g3/(k?1+t:1-t);
            const double sum=a+b+d+ga;
            for(unsigned v=0;v<nb;++v)
            for(unsigned n=0;n<nn;++n) {
                const double vb=endpoint(bias,r2>0?o.biasTolerance:0,v);
                const double vr=endpoint(ref,diff(o)?o.refTolerance:0,n);
                if(diff(o)&&(vr<o.uAdcPinMin||vr>o.uAdcPinMax))return false;
                const double fixed=b*vb+ga*vr;
                for(unsigned e=0;e<2;++e) {
                    const double u=e?o.uMeasMax:o.uMeasMin;
                    const double pin=(a*u+fixed)/sum;
                    const double adc=pin-vr;
                    if(!finite(pin)||!finite(adc)||
                       pin<o.uAdcPinMin||pin>o.uAdcPinMax||
                       adc<o.uAdcMin||adc>o.uAdcMax)return false;
                    const double drop1=std::fabs(u-pin),drop2=std::fabs(vb-pin),drop3=std::fabs(pin);
                    const double ia=drop1*a,ib=r2>0?drop2*b:0,ir=ga>0?std::fabs(vr-pin)*ga:0;
                    if(!finite(ia)||!finite(ib)||!finite(ir)||
                       ia>o.iInputMax||ib>o.iBiasMax||ir>o.iRefMax)return false;
                    out.iInputWorstA=high(out.iInputWorstA,ia);
                    out.iBiasWorstA=high(out.iBiasWorstA,ib);
                    out.iRefWorstA=high(out.iRefWorstA,ir);
                    d1max=high(d1max,drop1);
                    if(r2>0)d2max=high(d2max,drop2);
                    if(r3>0)d3max=high(d3max,drop3);
                    if(e){out.adcHighMin=low(out.adcHighMin,adc);out.adcHighMax=high(out.adcHighMax,adc);}
                    else {out.adcLowMin=low(out.adcLowMin,adc);out.adcLowMax=high(out.adcLowMax,adc);}
                    out.adcPinWorstMin=low(out.adcPinWorstMin,diff(o)?low(pin,vr):pin);
                    out.adcPinWorstMax=high(out.adcPinWorstMax,diff(o)?high(pin,vr):pin);
                }
            }
        }
        out.powerR1BoundW=d1max*d1max*g1/(1-t);
        out.powerR2BoundW=r2>0?d2max*d2max*g2/(1-t):0;
        out.powerR3BoundW=r3>0?d3max*d3max*g3/(1-t):0;
        return finite(out.powerR1BoundW)&&finite(out.powerR2BoundW)&&finite(out.powerR3BoundW)&&
               out.powerR1BoundW<=o.resistorPowerMax&&out.powerR2BoundW<=o.resistorPowerMax&&
               out.powerR3BoundW<=o.resistorPowerMax;
    }

    struct Key {
        double r1,r2,r3,minGain,centerError,rInput;
        DividerTopology circuit;
    };
    static bool better(const Key& a,const Key& b) {
        if(a.minGain!=b.minGain)return a.minGain>b.minGain;
        if(a.centerError!=b.centerError)return a.centerError<b.centerError;
        if(a.rInput!=b.rInput)return a.rInput>b.rInput;
        if(a.circuit!=b.circuit)return static_cast<unsigned>(a.circuit)<static_cast<unsigned>(b.circuit);
        if(a.r1!=b.r1)return a.r1<b.r1;
        if(a.r2!=b.r2)return a.r2<b.r2;
        return a.r3<b.r3;
    }

    template<std::size_t N>
    static void searchInterval(const VoltageDividerOptions& o,const ESeriesRange& range,
                               DividerTopology circuit,double r1,double fixedR2,
                               Key (&best)[N],std::size_t& used,VoltageDividerSearchResult& stats) {
        ++stats.intervals;
        const Interval q=feasibleInterval(o,range,circuit,r1,fixedR2);
        if(!q.ok)return;
        // R increases as q declines. Include one adjacent catalog value at
        // each bound as a safeguard against reciprocal/binary rounding.
        std::size_t begin=range.lowerBound(1/q.hi);
        if(begin>0)--begin;
        std::size_t end=range.upperBound(1/q.lo);
        if(end<range.size())++end;
        const bool varBias=circuit==DividerTopology::BiasedTwo;
        const double t=o.resistorTolerance/100;
        const double g1=1/r1,ga=adcG(o);
        for(std::size_t j=end;j>begin;--j) {
            const double rv=range.value(j-1),r2=varBias?rv:fixedR2,r3=varBias?0:rv;
            const double g2=conductance(r2),g3=conductance(r3);
            // GainMin monotonically decreases as the variable R decreases.
            // No later entry in this interval can beat a strictly higher gain.
            const double gain=(g1/(1+t))/(g1/(1+t)+(g2+g3)/(1-t)+ga);
            if(used==N&&gain<best[N-1].minGain)break;
            VoltageDividerResult v;
            ++stats.evaluated;
            if(!evaluateCore(o,circuit,r1,r2,r3,v))continue;
            const Key key={r1,r2,r3,v.gainMin,v.centerErrorV,v.rInput,circuit};
            std::size_t pos=0;
            while(pos<used&&!better(key,best[pos]))++pos;
            if(pos==N)continue;
            const std::size_t last=used<N?used:N-1;
            for(std::size_t i=last;i>pos;--i)best[i]=best[i-1];
            best[pos]=key;
            if(used<N)++used;
        }
    }

public:
    // Evaluate specified individual resistance values, whether or not they
    // are part of the E series. Returns false if they fail any SafeFit rule.
    static bool evaluate(const VoltageDividerOptions& o,double r1,double r2,double r3,
                         VoltageDividerResult& out) {
        const ESeriesRange range(o.series,o.resistorMin,o.resistorMax);
        if(!valid(o,range)||!finite(r1)||!finite(r2)||!finite(r3)||r1<=0||r2<0||r3<0||
           r1<o.resistorMin||r1>o.resistorMax||
           (r2>0&&(r2<o.resistorMin||r2>o.resistorMax))||
           (r3>0&&(r3<o.resistorMin||r3>o.resistorMax))||(!r2&&!r3))return false;
        const DividerTopology c=!r2?DividerTopology::Standard:
                               !r3?DividerTopology::BiasedTwo:DividerTopology::BiasedThree;
        return allowedCircuit(o,c)&&evaluateCore(o,c,r1,r2,r3,out);
    }

    template<std::size_t N=10,class Callback>
    VoltageDividerSearchResult find(const VoltageDividerOptions& o,Callback&& callback) const {
        static_assert(N>0,"VoltageDivider::find needs at least one result");
        const ESeriesRange range(o.series,o.resistorMin,o.resistorMax);
        VoltageDividerSearchResult stats={DividerStatus::InvalidOptions,0,0,0};
        if(!valid(o,range))return stats;
        if(!range.size()){stats.status=DividerStatus::NoSolution;return stats;}
        Key best[N];
        std::size_t used=0;
        for(std::size_t i=0;i<range.size();++i) {
            const double r1=range.value(i);
            if(allowedCircuit(o,DividerTopology::Standard))
                searchInterval(o,range,DividerTopology::Standard,r1,0,best,used,stats);
            if(allowedCircuit(o,DividerTopology::BiasedTwo))
                searchInterval(o,range,DividerTopology::BiasedTwo,r1,0,best,used,stats);
            if(allowedCircuit(o,DividerTopology::BiasedThree))
                for(std::size_t j=0;j<range.size();++j)
                    searchInterval(o,range,DividerTopology::BiasedThree,r1,range.value(j),best,used,stats);
        }
        stats.status=used?DividerStatus::Ok:DividerStatus::NoSolution;
        for(std::size_t i=0;i<used;++i) {
            VoltageDividerResult result;
            if(evaluateCore(o,best[i].circuit,best[i].r1,best[i].r2,best[i].r3,result)) {
                callback(result);++stats.count;
            }
        }
        return stats;
    }
};

} // namespace resistor
#endif
