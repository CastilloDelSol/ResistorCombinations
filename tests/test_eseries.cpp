#include <ESeries.h>
#include <cassert>
#include <cstdio>
using namespace resistor;
int main() {
    const unsigned counts[]={6,12,24,48,96,192};
    const ESeries values[]={ESeries::E6,ESeries::E12,ESeries::E24,ESeries::E48,ESeries::E96,ESeries::E192};
    for(unsigned i=0;i<6;++i) {
        const ESeriesRange r(values[i],100,100000);
        assert(r.valid()&&r.size()==3*counts[i]+1);
        assert(r.value(0)==100&&r.value(r.size()-1)==100000);
        for(std::size_t j=0;j<r.size();++j){
            assert(r.lowerBound(r.value(j))==j&&r.upperBound(r.value(j))==j+1);
            if(j)assert(r.value(j)>r.value(j-1));
        }
        const ESeriesRange all(values[i],1e-6,1e12);
        assert(all.valid()&&all.size()==18*counts[i]+1);
        assert(all.value(0)==1e-6&&all.value(all.size()-1)==1e12);
    }
    const ESeriesRange e24(ESeries::E24,100,999);
    const double reference[]={100,110,120,130,150,160,180,200,220,240,270,300,
                              330,360,390,430,470,510,560,620,680,750,820,910};
    for(unsigned i=0;i<24;++i)assert(e24.value(i)==reference[i]);
    assert(e24.nearest(145)==150&&e24.nearest(140)==130&&e24.nearest(5000)==910);
    const ESeriesRange e192(ESeries::E192,100,999),e96(ESeries::E96,100,999);
    assert(e192.size()==192&&e192.value(191)==988);
    for(unsigned i=0;i<96;++i)assert(e96.value(i)==e192.value(2*i));
    const ESeriesRange decimal(ESeries::E96,10.2,10.2);
    assert(decimal.valid()&&decimal.size()==1&&decimal.value(0)==10.2);
    const ESeriesRange no(ESeries::E6,101,110);
    assert(no.valid()&&!no.size());
    assert(!ESeriesRange(ESeries::E96,0,100).valid());
    assert(!ESeriesRange(static_cast<ESeries>(7),100,1000).valid());
    std::puts("E-series counts, exact tables, bounds and decimal values passed.");
}
