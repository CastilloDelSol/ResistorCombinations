#include <ResistorCombinations.h>
#include "../examples/PerformanceBenchmark/Catalogue.h"
#include "../examples/PerformanceBenchmark/NominalBenchmark.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <vector>

using namespace resistor;
using Clock=std::chrono::steady_clock;
static double seconds(Clock::time_point t) {
    return std::chrono::duration<double>(Clock::now()-t).count();
}

int main() {
    const ResistorCombinations g(benchmarkParts);
    SearchOptions o;o.targetResistance=9500;o.maxResistors=4;
    volatile double checksum=0;
    auto t=Clock::now();
    auto r=g.findClosest(o,[&](const Combo&c){checksum+=c.result;});
    const double closestTime=seconds(t);
    assert(r&&r.count==10);
    std::printf("Closest: %zu in %.6f s\n",r.count,closestTime);

    t=Clock::now();
    r=g.forEachSorted(nullptr,0,[](const Combo&){assert(false);},7400,12000,4);
    const double countTime=seconds(t);
    assert(r.status==Status::BufferTooSmall&&r.count==150353);
    std::printf("Range count: %zu in %.6f s\n",r.count,countTime);

    std::vector<ResistorCombinations::SortEntry> workspace(r.count);
    double previous=0;
    t=Clock::now();
    r=g.forEachSorted(workspace.data(),workspace.size(),[&](const Combo&c){
        assert(c.result>=previous);previous=c.result;checksum+=c.result;
    },7400,12000,4);
    const double sortedTime=seconds(t);
    assert(r&&r.count==workspace.size());
    std::printf("Range sorted: %zu in %.6f s, workspace %zu bytes\n",r.count,sortedTime,
                workspace.size()*sizeof(workspace[0]));
    t=Clock::now();
    const auto all=g.forEachSorted(nullptr,0,[](const Combo&){assert(false);},0,1e99,4);
    const double allTime=seconds(t);
    assert(all.status==Status::BufferTooSmall&&all.count==2743224);
    std::printf("All count: %zu in %.6f s\n",all.count,allTime);
    t=Clock::now(); const float f=nominalKernelBenchmark<float>(1000000);
    const double tf=seconds(t);
    t=Clock::now(); const double d=nominalKernelBenchmark<double>(1000000);
    const double td=seconds(t);
    std::printf("Nominal kernel float %.6f s, double %.6f s; checksums %.9g %.17g / %.12g\n",
                tf,td,double(f),d,double(checksum));
}
