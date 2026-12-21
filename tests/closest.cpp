#include <cstdio>
#include <ResistorCombinations.h>
#include "../examples/Closest/Catalogue.h"

using namespace resistor;

int main() {
    const ResistorCombinations generator(resistors);
    const double target = 9500.0;
    std::printf("Closest 10 combinations to %.3f ohm\n", target);
    std::printf("%-24s %-2s %12s %12s %12s %12s %15s %12s %12s %10s %10s %10s\n",
                "Type", "N", "R1(ohm)", "R2(ohm)", "R3(ohm)", "R4(ohm)",
                "Result(ohm)", "Delta(ohm)", "Delta(%)", "Tol(%)", "TC(ppm/C)", "Pmax(W)");
    const auto result = generator.findClosest(target, [&](const Combo& c) {
        const double delta = c.result - target;
        std::printf("%-24s %-2u %12.3f %12.3f %12.3f %12.3f %15.3f %+12.6f %+12.6f %10.5f %10.3f %10.4f\n",
                    typeToString(c.type), static_cast<unsigned>(c.count),
                    c.r1.value, c.r2.value, c.r3.value, c.r4.value, c.result,
                    delta, 100.0 * (delta / target), c.tolPercent, c.tempcoPPM, c.maxPowerW);
    });
    std::printf("Status: %s; results: %zu\n", statusToString(result.status), result.count);
    return result ? 0 : 1;
}
