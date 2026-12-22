#include <VoltageDivider.h>
#include <cstdio>
#include <chrono>
#include <cassert>
using namespace resistor;
static void run(const VoltageDividerOptions& o,const char* name){
    VoltageDividerResult result;
    const auto t=std::chrono::steady_clock::now();
    std::size_t count=0;
    const auto s=VoltageDivider().find<10>(o,[&](const VoltageDividerResult& r){if(count++==0)result=r;});
    const double millis=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
    assert(s&&s.count==10&&count==10);
    std::printf("%s: %s, R1=%.4g R2=%.4g R3=%.4g ohm, gain=%.8f offset=%+.8f V\n",
        name,dividerTopologyToString(result.circuit),result.r1,result.r2,result.r3,result.gain,result.offset);
    std::printf("  ADC nominal %.6f..%.6f V, worst %.6f..%.6f V, span %.4f%%, max Rth %.2f ohm\n",
        result.adcLow,result.adcHigh,result.adcLowMin,result.adcHighMax,result.utilizationPercent,result.rTheveninWorstMax);
    std::printf("  %llu intervals, %llu full evaluations, %.3f ms\n",
        (unsigned long long)s.intervals,(unsigned long long)s.evaluated,millis);
}
int main(){
    { VoltageDividerOptions o;
    // 0..24 V into a 3.3 V single-ended ADC.
    o.topology = DividerTopology::Standard;
    o.uMeasMin = 0;
    o.uMeasMax = 24;
    o.uAdcMin = 0;
    o.uAdcMax = 3.25; // leave a little physical-pin headroom
    o.uAdcPinMax = 3.3;
    run(o,"DividerStandard"); }
    { VoltageDividerOptions o;
    // -5..+5 V into a 3.3 V single-ended ADC; two resistors to
    // Umeas and a stiff 2.5 V bias source (no ground resistor).
    o.topology = DividerTopology::BiasedTwo;
    o.uMeasMin = -5;
    o.uMeasMax = 5;
    o.uAdcMin = 0.1;
    o.uAdcMax = 3.2;
    o.uBias = 2.5;
    o.biasTolerance = 0.1;
    run(o,"DividerBiasedTwo"); }
    { VoltageDividerOptions o;
    // -10..+10 V into a 3.3 V ADC; independent gain and offset
    // using a 2.048 V stiff external bias source.
    o.topology = DividerTopology::BiasedThree;
    o.uMeasMin = -10;
    o.uMeasMax = 10;
    o.uAdcMin = 0.2;
    o.uAdcMax = 3.0;
    o.uBias = 2.048;
    o.biasTolerance = 0.1;
    run(o,"DividerBiasedThree"); }
    { VoltageDividerOptions o;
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
    run(o,"DividerDifferential"); }
    return 0;
}
