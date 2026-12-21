#include <Arduino.h>
#include <ResistorCombinations.h>
#include "Catalogue.h"

using namespace resistor;
static const ResistorCombinations generator(resistors);
static const double target = 9500.0;

static void printClosest(const Combo& c) {
    const double delta = c.result - target;
    Serial.printf("%-24s %-2u %12.3f %12.3f %12.3f %12.3f %15.3f %+12.6f %+12.6f %10.5f %10.3f %10.4f\n",
                  typeToString(c.type), static_cast<unsigned>(c.count),
                  c.r1.value, c.r2.value, c.r3.value, c.r4.value, c.result,
                  delta, 100.0 * (delta / target), c.tolPercent, c.tempcoPPM, c.maxPowerW);
}

void setup() {
    Serial.begin(115200);
    delay(1500);
    Serial.printf("Closest 10 combinations to %.3f ohm\n", target);
    Serial.printf("%-24s %-2s %12s %12s %12s %12s %15s %12s %12s %10s %10s %10s\n",
                  "Type", "N", "R1(ohm)", "R2(ohm)", "R3(ohm)", "R4(ohm)",
                  "Result(ohm)", "Delta(ohm)", "Delta(%)", "Tol(%)", "TC(ppm/C)", "Pmax(W)");
    const ScanResult result = generator.findClosest(target, printClosest);
    Serial.printf("Status: %s; results: %u\n", statusToString(result.status),
                  static_cast<unsigned>(result.count));
}

void loop() {}
