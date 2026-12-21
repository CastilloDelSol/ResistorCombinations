#include <ResistorCombinations.h>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace resistor;

static bool near(double a,double b) {
    return std::fabs(a-b)<1e-10;
}

static bool same(const Combo& a,const Combo& b) {
    return a.type==b.type && a.count==b.count &&
           a.r1.value==b.r1.value && a.r2.value==b.r2.value &&
           a.r3.value==b.r3.value && a.r4.value==b.r4.value &&
           a.result==b.result && a.tolPercent==b.tolPercent &&
           a.tempcoPPM==b.tempcoPPM && a.maxPowerW==b.maxPowerW;
}

static bool fitsStock(const Combo& c,const Resistor* catalogue,
                      std::size_t n,bool allowRepeated) {
    const Resistor parts[]={c.r1,c.r2,c.r3,c.r4};
    for(std::size_t j=0;j<n;++j) {
        std::size_t used=0;
        for(std::size_t i=0;i<c.count;++i)
            if(parts[i].value==catalogue[j].value) ++used;
        if(used>catalogue[j].quantity || (!allowRepeated&&used>1))
            return false;
    }
    return true;
}

int main() {
    const Resistor allUnits[]={ {1.0,0.1,15.0,0.25,4} };
    const ResistorCombinations shunt(allUnits);
    SearchOptions o;o.targetResistance=1;o.minPowerW=1;o.maxResistors=4;
    std::size_t rank=0;
    auto r=shunt.findClosest(o,[&](const Combo& c){
        if(rank<2)assert(near(c.result,1)&&near(c.maxPowerW,1)&&near(c.tolPercent,.05));
        assert(near(c.tempcoPPM,15)&&c.count==4&&c.r1.quantity==4);
        ++rank;
    });
    assert(r&&r.count==4&&rank==4);

    // Literal stocks 0,1,2,3,4 and >4; repetition cannot exceed stock.
    const std::size_t expected[]={0,1,3,7,17,17};
    for(std::size_t q=0;q<6;++q) {
        const Resistor parts[]={{1,.1,15,.25,q}};
        const ResistorCombinations g(parts);
        r=g.forEach([&](const Combo& c){assert(c.count<=q);},0,100,4,true);
        assert(r&&r.count==expected[q]);
        r=g.forEach([&](const Combo& c){assert(c.count==1);},0,100,4,false);
        assert(r&&r.count==(q?1:0));
        rank=0;
        r=g.findClosest(o,[&](const Combo& c){assert(c.count<=q);++rank;});
        assert(r&&r.count==(q>=4?4:0)&&rank==r.count);
    }

    // Default and explicit unlimited behave as in preceding versions.
    const Resistor unlimited[]={{1,.1,15,.25,Resistor::Unlimited}};
    const Resistor defaultStock[]={{1,.1,15,.25}};
    assert(defaultStock[0].quantity==Resistor::Unlimited);
    assert(ResistorCombinations(unlimited).forEach([](const Combo&){},0,100,4,true).count==17);
    assert(ResistorCombinations(defaultStock).forEach([](const Combo&){},0,100,4,true).count==17);

    // Verify all four-part mixed-topology outputs against an independent
    // filter applied to unlimited enumeration; compare full sorted and
    // closest result orders after filtering, with zero and finite inventory.
    const Resistor stock[]={{100,.1,15,.25,0},{220,.2,-25,.5,1},
                            {470,.4,50,.125,2},{51,.3,1,.75,3},
                            {10,.1,15,.25,Resistor::Unlimited}};
    Resistor unlimitedCatalogue[5];
    for(std::size_t i=0;i<5;++i){
        unlimitedCatalogue[i]=stock[i];
        unlimitedCatalogue[i].quantity=Resistor::Unlimited;
    }
    const ResistorCombinations inventory(stock),reference(unlimitedCatalogue);
    for(bool repeat: {false,true}) {
        std::vector<Combo> expected;
        reference.forEach([&](const Combo& c){
            if(fitsStock(c,stock,5,repeat))expected.push_back(c);
        },0,1e9,4,true);
        std::size_t i=0;
        auto r=inventory.forEach([&](const Combo& c){
            assert(i<expected.size() && fitsStock(c,stock,5,repeat));
            assert(same(c,expected[i++]));
        },0,1e9,4,repeat);
        assert(r&&r.count==expected.size()&&i==expected.size());

        // With allowRepeated=false the reference enumeration was a
        // filtered repeated scan, which has identical eligible order.
        std::stable_sort(expected.begin(),expected.end());
        std::vector<ResistorCombinations::SortEntry> buffer(expected.size());
        i=0;
        r=inventory.forEachSorted(buffer.data(),buffer.size(),[&](const Combo& c){
            assert(i<expected.size()&&same(c,expected[i++]));
        },0,1e9,4,repeat);
        assert(r&&i==expected.size());

        // Top ten reference must retain the original enumeration order on ties,
        // so collect the reference again, this time including the power filter.
        expected.clear();
        o.targetResistance=155.0;o.minPowerW=.3;o.allowRepeated=repeat;
        reference.forEach([&](const Combo& c){
            if(fitsStock(c,stock,5,repeat))expected.push_back(c);
        },0,1e9,4,true,o.minPowerW);
        std::stable_sort(expected.begin(),expected.end(),[&](const Combo& a,const Combo& b){
            const double ea=std::fabs(a.result-o.targetResistance),eb=std::fabs(b.result-o.targetResistance);
            return ea==eb?a.count<b.count:ea<eb;
        });
        i=0;
        r=inventory.findClosest(o,[&](const Combo& c){
            assert(i<expected.size()&&i<10&&same(c,expected[i++]));
            assert(c.maxPowerW>=o.minPowerW);
        });
        assert(r&&i==std::min(std::size_t(10),expected.size()));
    }

    // Input validation now uses the public physical units.
    const Resistor bad[]={{1,100,15,.25,1}};
    assert(ResistorCombinations(bad).forEach([](const Combo&){assert(false);}).status==Status::InvalidCatalogue);
    const Resistor singles[]={{10,.1,-15,.25,1}};
    assert(ResistorCombinations(singles).forEach([](const Combo& c){
        assert(c.tolPercent==.1&&c.tempcoPPM==-15);
    }).count==1);

    // Repeated catalogue scans don't consume stock.
    assert(shunt.findClosest(o,[](const Combo&){}).status==Status::Ok);
    assert(allUnits[0].quantity==4);
    std::printf("Inventory and engineering-unit tests passed.\n");
}
