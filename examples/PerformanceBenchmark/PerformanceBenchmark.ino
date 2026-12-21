#include <Arduino.h>
#include <ResistorCombinations.h>
#include "Catalogue.h"
#include "NominalBenchmark.h"

using namespace resistor;
static const ResistorCombinations generator(benchmarkParts);
static Combo closest[10];

void setup() {
    Serial.begin(115200);
    delay(1500);
    Serial.println("ResistorCombinations v0.6.0 benchmark");
    SearchOptions opt;
    opt.targetResistance=9500;
    opt.maxResistors=4;

    size_t i=0;
    uint32_t t=micros();
    const auto nearest=generator.findClosest(opt,[&](const Combo& c){closest[i++]=c;});
    const uint32_t elapsed=micros()-t;
    Serial.printf("Closest: %s, %u results, %.3f ms (no serial in timed section)\n",
                  statusToString(nearest.status),unsigned(nearest.count),elapsed/1000.0);
    for(size_t j=0;j<i;++j){
        const Combo& c=closest[j];
        Serial.printf("%s %.9f ohm, %.3f W\n",formulaToString(c.type,c.count),c.result,c.maxPowerW);
    }
    // Count only, no candidate allocation; BufferTooSmall is expected.
    t=micros();
    const auto count=generator.forEachSorted(nullptr,0,[](const Combo&){},7400,12000,4);
    Serial.printf("Range count: %s, %u entries, %.3f ms\n",statusToString(count.status),
                  unsigned(count.count),(micros()-t)/1000.0);

    // Independent float/double arithmetic comparison; library remains double.
    const unsigned iterations=1000000;
    t=micros();
    const float f=nominalKernelBenchmark<float>(iterations);
    const uint32_t tf=micros()-t;
    t=micros();
    const double d=nominalKernelBenchmark<double>(iterations);
    const uint32_t td=micros()-t;
    Serial.printf("Nominal kernel float: %.3f ms, checksum %.9g\n",tf/1000.0,double(f));
    Serial.printf("Nominal kernel double: %.3f ms, checksum %.17g\n",td/1000.0,d);
}
void loop(){}
