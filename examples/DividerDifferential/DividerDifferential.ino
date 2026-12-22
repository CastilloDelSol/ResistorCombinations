#include <Arduino.h>
#include <VoltageDivider.h>
using namespace resistor;

// R1 = input branch, R2 = bias branch, R3 = ground branch.
// R2 or R3 printed as 0 means the branch is not fitted (open).
static void printDivider(const VoltageDividerResult& r) {
    Serial.print(dividerTopologyToString(r.circuit));
    Serial.print(F(" R1=")); Serial.print(r.r1, 3);
    Serial.print(F(" R2=")); Serial.print(r.r2, 3);
    Serial.print(F(" R3=")); Serial.println(r.r3, 3);
    Serial.print(F("  gain=")); Serial.print(r.gain, 8);
    Serial.print(F(" offset=")); Serial.println(r.offset, 8);
    Serial.print(F("  ADC nominal: ")); Serial.print(r.adcLow, 6);
    Serial.print(F(" .. ")); Serial.println(r.adcHigh, 6);
    Serial.print(F("  ADC worst: ")); Serial.print(r.adcLowMin, 6);
    Serial.print(F(" .. ")); Serial.println(r.adcHighMax, 6);
    Serial.print(F("  input impedance (ohm): ")); Serial.print(r.rInput, 1);
    Serial.print(F("  Rth worst (ohm): ")); Serial.println(r.rTheveninWorstMax, 1);
    Serial.print(F("  input worst (mA): ")); Serial.print(1000*r.iInputWorstA, 4);
    Serial.print(F("  bias worst (mA): ")); Serial.println(1000*r.iBiasWorstA, 4);
    Serial.print(F("  guaranteed utilization (%): ")); Serial.println(r.utilizationPercent, 3);
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println(F("VoltageDivider: differential divider with fixed negative input"));
    VoltageDividerOptions o;
    o.series = ESeries::E96;
    o.resistorTolerance = 1.0; // percent
    // -1..+7 V mapped near +/-1.024 V differential, 3.3 V ADC supply.
    // Requires two stiff bias/reference sources (or an equivalent circuit).
    // Both ADC pins are individually limited to 0..3.3 V.
    o.topology = DividerTopology::Differential;
    o.differentialCircuit = DividerTopology::BiasedThree;
    o.uMeasMin = -1;
    o.uMeasMax = 7;
    o.uAdcMin = -1.023; // headroom below nominal PGA limits
    o.uAdcMax = 1.023;
    o.uAdcPinMin = 0;
    o.uAdcPinMax = 3.3;
    o.uBias = 2.048;
    o.uRef = 1.65; // fixed AIN- voltage, not conversion reference
    o.biasTolerance = 0.1;
    o.refTolerance = 0.1;
    // rAdcInput remains ideal: see README for limitations of load model.

    const VoltageDivider divider;
    const unsigned long started = micros();
    unsigned long elapsed = 0;
    bool first = true;
    const auto result = divider.find<10>(o, [&](const VoltageDividerResult& r) {
        if (first) { elapsed = micros() - started; first = false; }
        printDivider(r);
    });
    if (first) elapsed = micros() - started;
    // Time to first callback excludes the actual Serial output of results.
    Serial.print(F("Search time (us): ")); Serial.println(elapsed);
    Serial.print(F("Status: ")); Serial.println(dividerStatusToString(result.status));
    Serial.print(F("Results: ")); Serial.println((unsigned long)result.count);
    Serial.print(F("Analytic intervals: ")); Serial.println((unsigned long)result.intervals);
    Serial.print(F("Complete corner evaluations: ")); Serial.println((unsigned long)result.evaluated);
}
void loop() {}
