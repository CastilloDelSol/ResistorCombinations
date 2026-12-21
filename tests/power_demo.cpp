#include <cstdio>
#include <ResistorCombinations.h>
using namespace resistor;

int main() {
    const Resistor parts[]={{1.0,0.1,15,0.25,4}};
    const ResistorCombinations generator(parts);
    SearchOptions options;
    options.targetResistance=1.0;
    options.minPowerW=1.0;
    options.maxResistors=4;
    options.allowRepeated=true;
    std::printf("Target %.3f ohm, minimum power %.3f W\n",
                options.targetResistance,options.minPowerW);
    const auto r=generator.findClosest(options,[](const Combo& c){
        std::printf("%-27s R=%9.5f ohm  Pmax=%7.4f W  Imax=%7.4f A  Umax=%7.4f V  RSS=%7.4f %%\n",
                    formulaToString(c.type,c.count),c.result,c.maxPowerW,
                    c.maxCurrentA,c.maxVoltageV,c.tolPercent);
    });
    std::printf("Status: %s; results: %zu\n",statusToString(r.status),r.count);
    return r?0:1;
}
