#include <Arduino.h>
#include <ResistorCombinations.h>

using namespace resistor;

// One catalogue type, exactly four physical resistors available.
static const Resistor parts[]={{1.0,0.1,15,0.25,4}};
static const ResistorCombinations generator(parts);

static void printCombo(const Combo& c) {
    Serial.printf("%-27s R=%9.5f ohm  Pmax=%7.4f W  Imax=%7.4f A  Umax=%7.4f V  RSS=%7.4f %%\n",
                  formulaToString(c.type,c.count),c.result,c.maxPowerW,
                  c.maxCurrentA,c.maxVoltageV,c.tolPercent);
}

void setup() {
    Serial.begin(115200);
    delay(1500);
    SearchOptions options;
    options.targetResistance=1.0;
    options.minPowerW=1.0;
    options.maxResistors=4;
    options.allowRepeated=true;

    Serial.printf("Target %.3f ohm, minimum power %.3f W\n",
                  options.targetResistance,options.minPowerW);
    const auto result=generator.findClosest(options,printCombo);
    Serial.printf("Status: %s; results: %u\n",statusToString(result.status),
                  static_cast<unsigned>(result.count));
}
void loop(){}
