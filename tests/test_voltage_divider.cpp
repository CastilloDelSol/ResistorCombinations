#include <VoltageDivider.h>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <vector>
#include <random>
using namespace resistor;

using Result=VoltageDividerResult;
using Options=VoltageDividerOptions;
static bool near(double a,double b) {
    return std::fabs(a-b)<=1e-10*std::max(1.0,std::max(std::fabs(a),std::fabs(b)));
}
static bool better(const Result&a,const Result&b) {
    if(a.gainMin!=b.gainMin)return a.gainMin>b.gainMin;
    if(a.centerErrorV!=b.centerErrorV)return a.centerErrorV<b.centerErrorV;
    if(a.rInput!=b.rInput)return a.rInput>b.rInput;
    if(a.circuit!=b.circuit)return static_cast<unsigned>(a.circuit)<static_cast<unsigned>(b.circuit);
    if(a.r1!=b.r1)return a.r1<b.r1;
    if(a.r2!=b.r2)return a.r2<b.r2;
    return a.r3<b.r3;
}
static bool same(const Result&a,const Result&b) {
    return a.circuit==b.circuit&&a.differential==b.differential&&a.r1==b.r1&&a.r2==b.r2&&a.r3==b.r3&&
        a.gainMin==b.gainMin&&a.centerErrorV==b.centerErrorV&&a.rInput==b.rInput;
}
static void checkCorners(const Options& o,const Result& v) {
    // Independent direct nodal calculation with actual resistor values at all corners.
    const bool diff=o.topology==DividerTopology::Differential;
    const double ref=diff?o.uRef:0;
    const double ga=std::isfinite(o.rAdcInput)?1/o.rAdcInput:0;
    double spanMin=1e300,lowMin=1e300,lowMax=-1e300,highMin=1e300,highMax=-1e300;
    for(int i:{-1,1})for(int j:{-1,1})for(int k:{-1,1})
    for(int b:{-1,1})for(int n:{-1,1}){
        const double r1=v.r1*(1+i*o.resistorTolerance*.01);
        const double r2=v.r2*(1+j*o.resistorTolerance*.01);
        const double r3=v.r3*(1+k*o.resistorTolerance*.01);
        const double g1=1/r1,g2=r2?1/r2:0,g3=r3?1/r3:0;
        const double bias=o.uBias*(1+b*o.biasTolerance*.01);
        const double vn=ref*(1+n*o.refTolerance*.01);
        const double den=g1+g2+g3+ga;
        assert(1/(g1+g2+g3)<=o.rTheveninMax+1e-9);
        assert(r1+1/(g2+g3+ga)+1e-9>=o.rInputMin);
        double adc[2];
        for(unsigned e=0;e<2;++e) {
            double u=e?o.uMeasMax:o.uMeasMin;
            const double p=(u/r1+bias*g2+vn*ga)/den;
            adc[e]=p-vn;
            assert(p>=o.uAdcPinMin-1e-12&&p<=o.uAdcPinMax+1e-12);
            assert(adc[e]>=o.uAdcMin-1e-12&&adc[e]<=o.uAdcMax+1e-12);
            if(diff)assert(vn>=o.uAdcPinMin-1e-12&&vn<=o.uAdcPinMax+1e-12);
            const double i1=std::abs(u-p)/r1,i2=std::abs(bias-p)*g2;
            assert(i1<=o.iInputMax+1e-14&&i2<=o.iBiasMax+1e-14);
            assert(i1<=v.iInputWorstA+1e-14&&i2<=v.iBiasWorstA+1e-14);
            assert((u-p)*(u-p)*g1<=v.powerR1BoundW+1e-14);
            assert((bias-p)*(bias-p)*g2<=v.powerR2BoundW+1e-14);
            assert(p*p*g3<=v.powerR3BoundW+1e-14);
        }
        spanMin=std::min(spanMin,adc[1]-adc[0]);
        lowMin=std::min(lowMin,adc[0]); lowMax=std::max(lowMax,adc[0]);
        highMin=std::min(highMin,adc[1]); highMax=std::max(highMax,adc[1]);
    }
    assert(near(spanMin/(o.uMeasMax-o.uMeasMin),v.gainMin));
    assert(near(lowMin,v.adcLowMin)&&near(lowMax,v.adcLowMax));
    assert(near(highMin,v.adcHighMin)&&near(highMax,v.adcHighMax));
}

static std::vector<Result> brute(const Options& o) {
    const ESeriesRange range(o.series,o.resistorMin,o.resistorMax);
    std::vector<Result> out;
    // All circuits, fixed R1 + either ground, bias, or both branches.
    for(std::size_t i=0;i<range.size();++i)
    for(std::size_t j=0;j<=range.size();++j)
    for(std::size_t k=0;k<=range.size();++k) {
        const double r1=range.value(i);
        const double r2=j?range.value(j-1):0,r3=k?range.value(k-1):0;
        Result v;
        if(VoltageDivider::evaluate(o,r1,r2,r3,v))out.push_back(v);
    }
    std::sort(out.begin(),out.end(),better);
    return out;
}

template<std::size_t N>
static void compare(const Options& o,const std::vector<Result>& expected) {
    std::size_t i=0;
    const auto stats=VoltageDivider().find<N>(o,[&](const Result& v) {
        if(i>=expected.size()||!same(v,expected[i])) {
            std::fprintf(stderr,"Rank %zu mismatch, topology %s, R %.8g %.8g %.8g, expected %.8g %.8g %.8g\n",
                        i,dividerTopologyToString(o.topology),v.r1,v.r2,v.r3,
                        i<expected.size()?expected[i].r1:0,i<expected.size()?expected[i].r2:0,i<expected.size()?expected[i].r3:0);
            std::abort();
        }
        checkCorners(o,v);
        ++i;
    });
    assert(i==std::min(N,expected.size())&&i==stats.count);
    assert(stats.status==(i?DividerStatus::Ok:DividerStatus::NoSolution));
}

int main() {
    Options o;
    o.series=ESeries::E12;o.resistorMin=100;o.resistorMax=10000;
    o.uMeasMax=24;o.uAdcMax=3.3;o.topology=DividerTopology::Standard;
    for(double tol:{0.0,1.0,5.0}) {
        o.resistorTolerance=tol;
        o.resistorMax=100000;
        const auto all=brute(o);
        assert(!all.empty());compare<1>(o,all);compare<10>(o,all);
    }

    o.series=ESeries::E12;o.resistorMax=22000;o.uMeasMin=-10;o.uMeasMax=10;
    o.uAdcMin=.2;o.uAdcMax=3;o.uBias=2.048;o.biasTolerance=.1;o.resistorTolerance=1;
    o.rAdcInput=1e6;o.topology=DividerTopology::BiasedThree;
    auto all=brute(o);assert(!all.empty());compare<10>(o,all);

    o.uMeasMin=-5;o.uMeasMax=5;o.uBias=2.5;o.uAdcMin=0;o.uAdcMax=3.3;
    o.topology=DividerTopology::BiasedTwo;
    all=brute(o);assert(!all.empty());compare<10>(o,all);

    o.uMeasMin=-1;o.uMeasMax=7;o.uAdcMin=-1.024;o.uAdcMax=1.024;
    o.uBias=2.048;o.uRef=1.65;o.refTolerance=.1;o.topology=DividerTopology::Differential;
    all=brute(o);assert(!all.empty());compare<10>(o,all);
    o.uAdcMin=-2.048;o.uAdcMax=2.048; // still physically pin-safe, partial FSR only
    all=brute(o);assert(!all.empty());compare<10>(o,all);

    // Independent fixed-divider calculations: R1=22k, grounded R3=3.3k.
    Options simple; simple.uMeasMax=24;simple.uAdcMax=3.3;
    simple.topology=DividerTopology::Standard;
    Result r;
    assert(VoltageDivider::evaluate(simple,22000,0,3300,r));
    assert(near(r.gain,3300.0/25300)&&near(r.adcHigh,24*3300.0/25300)&&near(r.rThevenin,22000.0*3300/25300));
    simple.rAdcInput=100000;assert(VoltageDivider::evaluate(simple,22000,0,3300,r));
    assert(near(r.gain,(1.0/22000)/(1.0/22000+1.0/3300+1.0/100000)));
    simple.iInputMax=.0001;assert(!VoltageDivider::evaluate(simple,22000,0,3300,r));
    simple.iInputMax=.001;simple.resistorPowerMax=.001;
    assert(!VoltageDivider::evaluate(simple,22000,0,3300,r));
    simple=Options();simple.uMeasMax=1;simple.uAdcMax=1;simple.topology=DividerTopology::Standard;
    simple.resistorTolerance=0;simple.rTheveninMax=500;simple.iInputMax=.0005;
    assert(VoltageDivider::evaluate(simple,1000,0,1000,r)); // exact limits
    compare<10>(simple,brute(simple));
    simple.resistorMin=101;simple.resistorMax=102;simple.series=ESeries::E6;
    assert(VoltageDivider().find(simple,[](const Result&){assert(false);}).status==DividerStatus::NoSolution);
    simple.uMeasMax=0;assert(VoltageDivider().find(simple,[](const Result&){assert(false);}).status==DividerStatus::InvalidOptions);

    // Random differential/offset/standard requests including failed searches,
    // power constraints, optional ADC load, negative bias and reference range.
    std::mt19937 gen(1907);
    std::uniform_real_distribution<double> unif(0,1);
    for(unsigned trial=0;trial<100;++trial) {
        Options f;
        f.series=ESeries::E6;f.resistorMin=1000;f.resistorMax=22000;
        f.uMeasMin=-3+5*unif(gen);f.uMeasMax=f.uMeasMin+3+15*unif(gen);
        f.uAdcMin=trial%4==3?-1.024:.1*unif(gen);
        f.uAdcMax=trial%4==3?1.024:2+unif(gen);
        f.topology=static_cast<DividerTopology>(trial%5);
        f.uBias=trial%12==1?-1:1+3*unif(gen);
        f.uRef=1+1.2*unif(gen);
        f.refTolerance=trial%2?.1:0;f.biasTolerance=trial%3?.2:0;
        f.resistorTolerance=trial%4==0?0:1+3*unif(gen);
        f.rInputMin=trial%2?10000:0;
        f.rTheveninMax=2000+8000*unif(gen);
        f.rAdcInput=trial%2?100000:std::numeric_limits<double>::infinity();
        f.resistorPowerMax=trial%3==0?.001:.25;
        f.iInputMax=.0002+.002*unif(gen);
        f.iBiasMax=.0002+.002*unif(gen);
        f.iRefMax=trial%2?1e-5:std::numeric_limits<double>::infinity();
        compare<10>(f,brute(f));
    }
    // Robust randomized and exact-bound comparisons above use the same
    // evaluator but independently enumerate every E-series candidate.
    std::puts("VoltageDivider: four use cases, direct corner checks and 100 exhaustive randomized searches passed.");
}
