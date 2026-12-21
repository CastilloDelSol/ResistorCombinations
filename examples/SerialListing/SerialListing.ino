#include <Arduino.h>
#include <ResistorCombinations.h>
#include "Catalogue.h"

using namespace resistor;

static const ResistorCombinations generator(resistors);

// Compact keys only, no full Combo array. 2300 * 16 = 36,800 bytes
// on architectures where sizeof(SortEntry) == 16.
static ResistorCombinations::SortEntry workspace[2300];

static void printCombo(const Combo& c) {
    Serial.printf("%-24s %-2u %12.3f %12.3f %12.3f %12.3f %15.3f %10.5f %10.3f %10.4f\n",
                  typeToString(c.type), static_cast<unsigned>(c.count),
                  c.r1.value, c.r2.value, c.r3.value, c.r4.value,
                  c.result, c.tolPercent, c.tempcoPPM, c.maxPowerW);
}

void setup() {
    Serial.begin(115200);
    delay(1500);
    Serial.printf("Resistor combinations %.0f to %.0f ohm\n", Rmin, Rmax);
    Serial.printf("Sorting workspace: %u bytes\n", static_cast<unsigned>(sizeof(workspace)));
    Serial.printf("%-24s %-2s %12s %12s %12s %12s %15s %10s %10s %10s\n",
                  "Type", "N", "R1(ohm)", "R2(ohm)", "R3(ohm)", "R4(ohm)",
                  "Result(ohm)", "Tol(%)", "TC(ppm/C)", "Pmax(W)");

    ScanResult result = generator.forEachSorted(workspace, printCombo, Rmin, Rmax, 3, true);
    if (result.status == Status::BufferTooSmall) {
        Serial.printf("Need %u sorting entries; falling back to unsorted stream.\n",
                      static_cast<unsigned>(result.count));
        result = generator.forEach(printCombo, Rmin, Rmax, 3, true);
    }
    Serial.printf("Status: %s; total combinations: %u\n",
                  statusToString(result.status), static_cast<unsigned>(result.count));
}

void loop() {}
