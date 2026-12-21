#include <ResistorCombinations.h>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>
#include <limits>
using namespace resistor;

static bool eq(double a,double b) {return a==b||(std::isnan(a)&&std::isnan(b));}
static bool samePart(const Resistor& a,const Resistor& b) {
    return eq(a.value,b.value)&&eq(a.tolPercent,b.tolPercent)&&eq(a.tempcoPPM,b.tempcoPPM)
        &&eq(a.powerW,b.powerW)&&a.quantity==b.quantity;
}
static bool same(const Combo& a,const Combo& b) {
    return a.type==b.type&&a.count==b.count&&a.topology==b.topology
        &&samePart(a.r1,b.r1)&&samePart(a.r2,b.r2)&&samePart(a.r3,b.r3)&&samePart(a.r4,b.r4)
        &&eq(a.result,b.result)&&eq(a.tolPercent,b.tolPercent)&&eq(a.tempcoPPM,b.tempcoPPM)
        &&eq(a.maxPowerW,b.maxPowerW)&&eq(a.maxCurrentA,b.maxCurrentA)&&eq(a.maxVoltageV,b.maxVoltageV);
}

int main(){
    // Duplicate nominal types deliberately stress exact tie ordering,
    // power threshold, distinct stock identities, and unknown ratings.
    const Resistor p[]={{1,.1,10,.25,4},{1,.2,-20,.5,3},{2,.1,15,.25,2},
                        {2,.2,25,.75,1},{4,.1,15,0,2},{8,.1,15}};
    const ResistorCombinations g(p);
    for(bool repeat:{false,true}) for(double power:{0.0,.125,.25,.5,1.0}) {
        std::vector<Combo> all,ranked;
        const auto sr=g.forEach([&](const Combo& c){
            if(c.result>=.5&&c.result<=9&&(power==0||(c.hasPowerRating()&&c.maxPowerW>=power)))
                all.push_back(c);
        },0,100,4,repeat);
        assert(sr);
        // Count-only and insufficient buffer must not emit anything.
        const auto count=g.forEachSorted(nullptr,0,[](const Combo&){assert(false);},.5,9,4,repeat,power);
        assert(count.count==all.size());
        assert(count.status==(all.empty()?Status::Ok:Status::BufferTooSmall));
        ranked=all;
        std::stable_sort(ranked.begin(),ranked.end());
        std::vector<ResistorCombinations::SortEntry> workspace(ranked.size());
        std::size_t n=0;
        const auto r=g.forEachSorted(workspace.data(),workspace.size(),[&](const Combo& c){
            assert(n<ranked.size()&&same(c,ranked[n++]));},.5,9,4,repeat,power);
        assert(r&&n==ranked.size());
        if(!ranked.empty()){
            const auto fail=g.forEachSorted(workspace.data(),ranked.size()-1,[](const Combo&){assert(false);},.5,9,4,repeat,power);
            assert(fail.status==Status::BufferTooSmall&&fail.count==ranked.size());
        }
        for(double target:{.6,1.0,2.0,4.0,9.0}){
            SearchOptions o;o.maxResistors=4;o.allowRepeated=repeat;o.minPowerW=power;
            o.rMin=.5;o.rMax=9;o.targetResistance=target;
            ranked=all;
            std::stable_sort(ranked.begin(),ranked.end(),[&](const Combo&a,const Combo&b){
                const double ea=std::fabs(a.result-target),eb=std::fabs(b.result-target);
                return ea<eb||(ea==eb&&a.count<b.count);
            });
            n=0;
            const auto best=g.findClosest(o,[&](const Combo&c){assert(n<ranked.size()&&same(c,ranked[n++]));});
            assert(best&&n==std::min(std::size_t(10),ranked.size()));
            n=0;
            const auto first=g.findClosest<1>(o,[&](const Combo&c){assert(same(c,ranked[n++]));});
            assert(first&&n==std::min(std::size_t(1),ranked.size()));
        }
    }
    // A series overflow should still fail even if it is outside the range.
    const Resistor huge[]={{std::numeric_limits<double>::max(),0,0,.25,2}};
    const ResistorCombinations bad(huge);
    const auto nr=bad.findClosest(1,[](const Combo&){assert(false);},2);
    assert(nr.status==Status::NumericError);
    const auto count=bad.forEachSorted(nullptr,0,[](const Combo&){assert(false);},0,1,2);
    assert(count.status==Status::NumericError);
    std::puts("Lazy evaluation, exact ties, power filters and buffer tests passed.");
}
