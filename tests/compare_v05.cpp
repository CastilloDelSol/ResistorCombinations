// Compile against both versions without shipping a second implementation:
// g++ -std=c++11 -O2 -Isrc -DRESISTOR_V05_HEADER='"/absolute/path/ResistorCombinations.h"' tests/compare_v05.cpp -o compare_v05
#ifndef RESISTOR_V05_HEADER
#error Define RESISTOR_V05_HEADER as the quoted path of the original v0.5.0 header.
#endif
#define resistor old_resistor
#include RESISTOR_V05_HEADER
#undef resistor
#undef RESISTOR_COMBINATIONS_H
#include <ResistorCombinations.h>
#include "../examples/PerformanceBenchmark/Catalogue.h"
#include <vector>
#include <cassert>
#include <cstdio>
#include <cmath>

static bool eq(double a,double b){return a==b||(std::isnan(a)&&std::isnan(b));}
static bool samePart(const resistor::Resistor& a,const old_resistor::Resistor& b){
 return eq(a.value,b.value)&&eq(a.tolPercent,b.tolPercent)&&eq(a.tempcoPPM,b.tempcoPPM)&&eq(a.powerW,b.powerW)&&a.quantity==b.quantity;
}
static bool same(const resistor::Combo& a,const old_resistor::Combo& b){
 return unsigned(a.type)==unsigned(b.type)&&a.count==b.count&&a.topology==b.topology
 &&samePart(a.r1,b.r1)&&samePart(a.r2,b.r2)&&samePart(a.r3,b.r3)&&samePart(a.r4,b.r4)
 &&eq(a.result,b.result)&&eq(a.tolPercent,b.tolPercent)&&eq(a.tempcoPPM,b.tempcoPPM)
 &&eq(a.maxPowerW,b.maxPowerW)&&eq(a.maxCurrentA,b.maxCurrentA)&&eq(a.maxVoltageV,b.maxVoltageV);
}
int main(){
 constexpr size_t n=sizeof(benchmarkParts)/sizeof(benchmarkParts[0]);
 old_resistor::Resistor oldParts[n];
 for(size_t i=0;i<n;++i){const auto& p=benchmarkParts[i];oldParts[i]={p.value,p.tolPercent,p.tempcoPPM,p.powerW,p.quantity};}
 const old_resistor::ResistorCombinations old(oldParts);
 const resistor::ResistorCombinations now(benchmarkParts);
 std::vector<old_resistor::ResistorCombinations::SortEntry> ob(150353);
 std::vector<resistor::ResistorCombinations::SortEntry> nb(ob.size());
 std::vector<old_resistor::Combo> expected;
 const auto a=old.forEachSorted(ob.data(),ob.size(),[&](const old_resistor::Combo& c){expected.push_back(c);},7400,12000,4);
 size_t ix=0;
 const auto b=now.forEachSorted(nb.data(),nb.size(),[&](const resistor::Combo& c){assert(ix<expected.size()&&same(c,expected[ix++]));},7400,12000,4);
 assert(a&&b&&a.count==b.count&&ix==expected.size());
 for(size_t i=0;i<ob.size();++i)assert(ob[i].packed==nb[i].packed&&ob[i].resistance==nb[i].resistance);
 const size_t exactSortedCount=ix;
 for(double target:{1.0,12.0,9500.0,10000000.5})for(double power:{0.0,.3,1.0}){
  old_resistor::SearchOptions oo;oo.targetResistance=target;oo.maxResistors=4;oo.minPowerW=power;
  resistor::SearchOptions no;no.targetResistance=target;no.maxResistors=4;no.minPowerW=power;
  expected.clear();ix=0;
  auto r1=old.findClosest(oo,[&](const old_resistor::Combo& c){expected.push_back(c);});
  auto r2=now.findClosest(no,[&](const resistor::Combo& c){assert(ix<expected.size()&&same(c,expected[ix++]));});
  assert(r1&&r2&&r1.count==r2.count&&ix==expected.size());
 }
 printf("Exact v0.5.0 vs v0.6.0 comparison: %zu sorted results, all public fields and packed order identical; 12 top-N searches matched.\n",exactSortedCount);
}
