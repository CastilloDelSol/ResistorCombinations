#include <cstdio>
#include <ResistorCombinations.h>
#include "../examples/SerialListing/Catalogue.h"

using namespace resistor;

static ResistorCombinations::SortEntry workspace[2300];

int main() {
    const ResistorCombinations generator(resistors);
    std::printf("%-24s %-2s %12s %12s %12s %12s %15s %10s %10s %10s\n",
                "Type", "N", "R1(ohm)", "R2(ohm)", "R3(ohm)", "R4(ohm)",
                "Result(ohm)", "Tol(%)", "TC(ppm/C)", "Pmax(W)");
    std::size_t counts[4] = {};
    const auto result = generator.forEachSorted(workspace, [&](const Combo& c) {
        ++counts[c.count];
        std::printf("%-24s %-2u %12.3f %12.3f %12.3f %12.3f %15.3f %10.5f %10.3f %10.4f\n",
                    typeToString(c.type), static_cast<unsigned>(c.count), c.r1.value,
                    c.r2.value,c.r3.value,c.r4.value,c.result,c.tolPercent,c.tempcoPPM,c.maxPowerW);
    }, Rmin, Rmax, 3, true);
    std::printf("Status: %s; total: %zu (1: %zu, 2: %zu, 3: %zu)\n",
                statusToString(result.status), result.count,counts[1],counts[2],counts[3]);
    return result ? 0 : 1;
}
