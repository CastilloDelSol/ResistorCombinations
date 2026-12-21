#include <ResistorCombinations.h>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>
#include <sstream>
#include <vector>
using namespace resistor;

static bool near(double a,double b,double tol=1e-8) {
    return std::abs(a-b)<=tol*std::max(1.0,std::abs(b));
}
static double par(double a,double b) {return 1.0/(1.0/a+1.0/b);}

// Independent explicit nominal formula for every topology.
static double nominal(ComboType t,std::size_t n,const double* r) {
    const double a=r[0],b=r[1],c=r[2],d=r[3];
    switch(t) {
        case ComboType::Single:return a;
        case ComboType::Series:return n==2?a+b:n==3?a+b+c:a+b+c+d;
        case ComboType::Parallel:return n==2?par(a,b):n==3?1/(1/a+1/b+1/c):1/(1/a+1/b+1/c+1/d);
        case ComboType::SeriesParallel:return a+par(b,c);
        case ComboType::ParallelSeries:return par(a,b+c);
        case ComboType::SeriesParallelPair:return a+b+par(c,d);
        case ComboType::ParallelSeriesPair:return 1/(1/a+1/b+1/(c+d));
        case ComboType::SeriesParallelPairs:return par(a,b)+par(c,d);
        case ComboType::ParallelSeriesPairs:return par(a+b,c+d);
        case ComboType::SeriesParallelTriple:return a+1/(1/b+1/c+1/d);
        case ComboType::ParallelSeriesTriple:return par(a,b+c+d);
        case ComboType::SeriesParallelSeries:return a+par(b,c+d);
        case ComboType::ParallelSeriesParallel:return par(a,b+par(c,d));
    }
    assert(false);return 0;
}

static void verify(const Combo& c) {
    const Resistor parts[]={c.r1,c.r2,c.r3,c.r4};
    double r[]={c.r1.value,c.r2.value,c.r3.value,c.r4.value};
    const double base=nominal(c.type,c.count,r);
    assert(near(c.result,base));
    // The normalized resistance derivative equals the resistor's fraction
    // of the network power. Numerical differentiation is independent of
    // the evaluator's recursive sensitivity and power implementation.
    double variance=0,tcr=0,pmax=std::numeric_limits<double>::infinity(),sum=0;
    for(std::size_t i=0;i<c.count;++i) {
        const double ri=r[i],h=1e-5*ri;
        r[i]=ri+h;const double plus=nominal(c.type,c.count,r);
        r[i]=ri-h;const double minus=nominal(c.type,c.count,r);
        r[i]=ri;
        const double w=(plus-minus)/(2*h)*ri/base;
        assert(w>0);
        sum+=w;
        variance+=std::pow(w*parts[i].tolPercent,2);
        tcr+=w*parts[i].tempcoPPM;
        pmax=std::min(pmax,parts[i].powerW/w);
    }
    assert(near(sum,1));
    assert(near(c.tolPercent,std::sqrt(variance)));
    assert(near(c.tempcoPPM,tcr));
    assert(c.hasPowerRating());
    assert(near(c.maxPowerW,pmax));
    assert(near(c.maxCurrentA,std::sqrt(pmax/base)));
    assert(near(c.maxVoltageV,std::sqrt(pmax*base)));
}

static std::vector<Combo> collect(const ResistorCombinations& g,bool repeat,double p=0) {
    std::vector<Combo> out;
    const auto r=g.forEach([&](const Combo& c){out.push_back(c);},0,1e9,4,repeat,p);
    assert(r && r.count==out.size());
    return out;
}

static bool same(const Combo& a,const Combo& b) {
    return a.type==b.type && a.count==b.count && a.result==b.result &&
           a.r1.value==b.r1.value && a.r2.value==b.r2.value &&
           a.r3.value==b.r3.value && a.r4.value==b.r4.value &&
           a.topology==b.topology && a.maxPowerW==b.maxPowerW;
}

int main() {
    const Resistor a[]={{100,.1,15,.25},{220,.2,-25,.5},
                       {470,.4,50,.125},{51,.3,1,.75}};
    const ResistorCombinations g(a);
    auto distinct=collect(g,false);
    assert(distinct.size()==100);
    auto repeated=collect(g,true);
    // n=4: 4 + 20 + 120 + 860 = 1004.
    assert(repeated.size()==1004);
    std::set<std::string> seen;
    std::size_t n4=0;
    for(const auto& c:repeated) {
        verify(c);
        std::ostringstream key;
        key<<int(c.type)<<':'<<c.count<<':'<<c.r1.value<<':'<<c.r2.value<<':'<<c.r3.value<<':'<<c.r4.value;
        assert(seen.insert(key.str()).second);
        if(c.count==4)++n4;
    }
    assert(n4==860);
    std::size_t n4Distinct=0;
    for(const auto& c:distinct)if(c.count==4)++n4Distinct;
    assert(n4Distinct==52);

    // Check full sorted stream and both bounds.
    std::stable_sort(repeated.begin(),repeated.end());
    std::vector<ResistorCombinations::SortEntry> buffer(repeated.size());
    std::size_t i=0;
    auto sr=g.forEachSorted(buffer.data(),buffer.size(),[&](const Combo& c) {
        assert(i<repeated.size()&&same(c,repeated[i++]));},0,1e9,4,true);
    assert(sr&&i==repeated.size());

    // Independent full sort vs bounded top ten, with a nontrivial power filter.
    SearchOptions o;o.targetResistance=123.4;o.maxResistors=4;o.minPowerW=.4;
    auto eligible=collect(g,true,o.minPowerW);
    assert(!eligible.empty());
    std::stable_sort(eligible.begin(),eligible.end(),[&](const Combo& a,const Combo& b){
        const double ea=std::fabs(a.result-o.targetResistance),eb=std::fabs(b.result-o.targetResistance);
        return ea!=eb?ea<eb:a.count<b.count;
    });
    i=0;
    auto cr=g.findClosest(o,[&](const Combo& c){
        assert(i<eligible.size()&&i<10&&same(c,eligible[i++]));
        assert(c.maxPowerW>=o.minPowerW);
    });
    assert(cr&&i==std::min(std::size_t(10),eligible.size()));

    const Resistor one[]={{1,.1,15,.25}};
    const ResistorCombinations sh(one);
    assert(collect(sh,true).size()==17);
    o.targetResistance=1;o.minPowerW=1;o.maxResistors=4;
    i=0;
    cr=sh.findClosest(o,[&](const Combo& c){
        assert(c.count==4&&near(c.maxPowerW,1));
        if(i<2){
            assert(near(c.result,1)&&near(c.maxCurrentA,1)&&near(c.maxVoltageV,1));
            assert(c.type==ComboType::SeriesParallelPairs||c.type==ComboType::ParallelSeriesPairs);
        }
        ++i;
    });
    assert(cr&&i==4);
    o.allowRepeated=false;
    assert(sh.findClosest(o,[](const Combo&){assert(false);}).count==0);

    // Unknown ratings are propagated, not taken as zero or infinity.
    const Resistor unknownParts[]={{1},{3,0,0,.25}};
    const ResistorCombinations u(unknownParts);
    std::size_t unknownCount=0;
    assert(u.forEach([&](const Combo& c){
        if(!c.hasPowerRating()) {
            ++unknownCount;
            assert(std::isnan(c.maxPowerW)&&std::isnan(c.maxCurrentA)&&std::isnan(c.maxVoltageV));
        }
    },0,100,2,false));
    assert(unknownCount==3);
    o.targetResistance=4;o.minPowerW=.01;o.allowRepeated=false;o.maxResistors=2;
    assert(u.findClosest(o,[](const Combo& c){assert(c.hasPowerRating()&&c.count==1);}).count==1);

    // Unequal part limits: the largest power fraction is the bottleneck.
    const Resistor two[]={{1,0,0,.25},{3,0,0,.25}};
    const ResistorCombinations pair(two);
    assert(pair.forEach([](const Combo& c){
        if(c.count==2) assert(near(c.maxPowerW,1.0/3));
    },0,100,2,false).count==4);
    const Resistor zero[]={{1,0,0,0}};
    assert(ResistorCombinations(zero).forEach([](const Combo& c){assert(c.hasPowerRating()&&c.maxPowerW==0);},0,100,4,true).count==17);
    const Resistor bad[]={{1,0,0,-1}};
    assert(ResistorCombinations(bad).forEach([](const Combo&){assert(false);}).status==Status::InvalidCatalogue);
    o.minPowerW=-1;
    assert(g.findClosest(o,[](const Combo&){}).status==Status::InvalidOptions);

    Resistor many[27];
    for(std::size_t j=0;j<27;++j)many[j]=Resistor(j+1,.1,15,.25);
    std::size_t counts[5]={};
    const auto all=ResistorCombinations(many).forEach([&](const Combo& c){++counts[c.count];},0,1e9,4,true);
    assert(all&&all.count==1260783&&counts[4]==1232280);
    // Four 14-bit indices round trip, including the largest supported index.
    std::vector<Resistor> large(16384,Resistor(1));
    large.back()=Resistor(1000);
    ResistorCombinations largeGenerator(large.data(),large.size());
    assert(largeGenerator.findClosest<1>(1000,[](const Combo& c){assert(c.r1.value==1000);},1).count==1);
    std::printf("Four-part power, sorting and count tests passed. Sort entry: %zu bytes.\n",
                sizeof(ResistorCombinations::SortEntry));
}
