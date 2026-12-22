# VoltageDivider

The divider API is part of ResistorNetworks, a header-only C++11 library in
namespace `resistor`. It uses one preferred-number resistor per branch and
models static DC without dynamic allocation.

## Circuits

R1 always connects the measured source to the positive ADC node. R2 is the
bias branch and R3 the ground branch. A zero resistance in an absent branch
means **open/not fitted**, NOT a physical short circuit.

| Mode | R1 | R2 | R3 | ADC reading |
|---|---|---|---|---|
| Standard | Input | Absent | Ground | Positive pin relative to ground |
| BiasedTwo | Input | External bias | Absent | Positive pin relative to ground |
| BiasedThree | Input | External bias | Ground | Positive pin relative to ground |
| Differential | Input | Optional bias | Optional ground | Positive pin minus fixed AIN- |

Differential uses the same three passive circuits; select the allowed
physical circuit with differentialCircuit (Auto, Standard, BiasedTwo,
BiasedThree). Auto in single-ended mode selects all applicable circuits.
A zero uBias disables the bias branch. A nonzero negative bias is allowed
if the actual measurement and physical pin limits are still satisfied.
The bias and fixed AIN- sources are externally provided and ideal/stiff
in this model, NOT the ADC's internal conversion reference. Both must be
able to maintain their voltage with the calculated loading.

## Quick start (desktop C++11 or Arduino)

```cpp
#include <VoltageDivider.h>
using namespace resistor;

VoltageDividerOptions o;
o.topology = DividerTopology::Standard;
o.uMeasMin = 0;
o.uMeasMax = 24;
o.uAdcMin = 0;
o.uAdcMax = 3.25;
o.uAdcPinMax = 3.3;

const VoltageDivider divider;
auto result = divider.find<10>(o, [](const VoltageDividerResult& c) {
    // Desktop: printf(...); Arduino: Serial.print(...);
    // c.r1, c.r2, c.r3, c.gain, c.offset, c.adcLow, c.adcHigh, ...
});
```

The callback receives a temporary const reference, in best-first order.
Do not retain it; copy fields if needed. Keep options alive and unchanged through the search and callbacks. No callback on invalid options or if
no safe solutions exist. N is compile-time configurable (default 10).
SearchResult includes status, count, 64-bit intervals and evaluated counters.
The latter counts complete corner evaluations while searching, excluding
reconstruction of the returned results.

## Options and units

| Field | Default / units |
|---|---|
| uMeasMin / uMeasMax | Required voltage span, V |
| uAdcMin / uAdcMax | Required permitted reading range, V |
| uAdcPinMin / uAdcPinMax | 0 / 3.3 V; actual allowed voltage at either physical ADC pin |
| uBias | 0 V; external bias, nonzero required for biased modes |
| uRef | 0 V; fixed negative input in differential mode |
| resistorTolerance | 1%; independent tolerance per resistor |
| biasTolerance / refTolerance | 0%; independent voltage-source tolerances |
| resistorMin / resistorMax | 100 / 100000 ohm |
| rTheveninMax | 10000 ohm (unloaded source output impedance) |
| rInputMin | 0 ohm, optional minimum incremental input impedance including ADC static load |
| rAdcInput | infinity ohm, optional static resistive load to AIN- (ground in single-ended) |
| iInputMax / iBiasMax | 0.001 A each; maximum absolute branch currents |
| iRefMax | infinity A; maximum modeled resistive ADC load current |
| resistorPowerMax | 0.25 W; usable derated continuous limit per resistor |
| series | E96 |
| topology | Auto (single-ended); select Differential explicitly |
| differentialCircuit | Auto, applicable only to Differential |

Positive limits can be disabled by setting infinity where appropriate.
Select real pin voltage limits and conversion range separately. For a signed
differential ADC, the positive pin cannot go negative merely because the
conversion result is negative. Use a little headroom below clipping.
At 3.3 V, a fixed AIN- cannot accommodate a full 4.096 V positive-pin swing,
so the +/-1.024 V range is appropriate for the included differential example.
No hardware reference or ADC model is chosen implicitly.

## Equations and safety model

Let G1, G2, G3 be the branch conductances (zero for absent branches),
and GA = 1/rAdcInput. Let Vref be AIN- or ground in single-ended mode.

```
D = G1 + G2 + G3 + GA
Vplus = (G1*Umeas + G2*Ubias + GA*Vref) / D
Uadc = Vplus - Vref
gain = G1/D
offset = (G2*Ubias + GA*Vref)/D - Vref
Rth = 1/(G1+G2+G3)
Rin = R1 + 1/(G2+G3+GA)
Iinput = G1*(Umeas-Vplus)
Ibias = G2*(Ubias-Vplus)
Iref = GA*(Vref-Vplus)
```

All input endpoints and independent resistor/bias/reference tolerance corners
are checked. With positive conductances, the gain remains positive. For a
linear fractional expression each independent resistor conductance and
source voltage reaches its extrema at the corners when the remaining
variables are fixed. Current limits are absolute (source or sink).
Output pin limits, reading limits, impedance limits, and current limits
are hard constraints. Resistor power is checked using a conservative
upper bound: squared maximum branch voltage drop divided by its minimum
tolerance resistance. This may reject a physically feasible candidate near a
power limit; the bound is not claimed to be an exact worst-case power.
Nominal maximum power is also returned for each part.

SafeFit ranking:
1. Maximize minimum gain (guaranteed span utilization).
2. Minimize absolute nominal midpoint error.
3. Prefer higher nominal incremental input impedance.
4. Deterministic topology/resistor order on exact ties.

Result includes actual circuit, differential flag, resistances, affine gain
and offset, worst gain limits, nominal endpoint voltages, both endpoint
intervals, physical-pin extrema, utilization, nominal and worst-case
impedances, absolute worst-case currents, nominal resistor power peaks and
conservative resistor power bounds. The measured-source output resistance
and bias/reference output resistances are assumed zero; include their
effects separately before designing high-impedance or precision circuits.

**Scope:** static DC, bounded supplied tolerances only. The optional constant
resistance ADC load is a simplified model, not the switched-capacitor input
of a real ADC, and does not model an additional common-mode load. No sampling
settling, ADC offset/gain/INL, ADC supply variation, overvoltage protection,
reference drive dynamics, self-heating, temperature variation outside entered
tolerances, surge or startup behavior. Account for these separately. SafeFit
is mandatory within the static model, not a hardware safety certification.

## E-series API

```cpp
ESeriesRange values(ESeries::E96, 100, 100000);
if (values.valid()) {
    // values.size(), values.value(i), values.lowerBound(target),
    // values.upperBound(target), values.nearest(target)
}
```

Inclusive value range 1e-6 to 1e12 ohm; empty valid ranges return no values
and nearest returns NaN. value(i) returns zero if index is invalid.
lowerBound/upperBound return zero-based insertion positions in the range.
Actual preferred values use the IEC 60063 tables reproduced by
[Vishay, document 28372](https://www.vishay.com/docs/28372/e-series.pdf).
E6/E12 use the E24 subset; E48/E96 use the E192 subset, preserving historical
rounding rather than approximating the preferred values by a generic power
formula. Arrays use flash storage on classic AVR.

## Search performance

For one fixed R1 (and fixed R2 for three branches), voltage/current/impedance
limits give linear inequalities in the remaining nominal conductance q=1/R.
For fixed-bias current with a variable bias branch, multiplying by its
positive denominator also gives a linear inequality. Intersect these
intervals at the independent tolerance corners, then binary search the
sorted E-series range. Test candidates in descending variable resistance
(and hence nonincreasing guaranteed gain), stopping when the current top-N
threshold cannot be improved. Final candidates pass strict full corner
validation, including the conservative power bound. Bounds are padded
slightly for roundoff and adjacent catalog values rechecked. This is not a
heuristic truncation or a nominal-only filter.

Standard/BiasedTwo examine O(m) intervals; BiasedThree O(m²), each followed by
binary searches and possible candidate checks. With heavily restrictive
filters/ties the worst-case number of evaluated candidates can still rise to
O(m³). No heap allocation, no expanded resistor tables. Top-N keys use a
small stack buffer proportional to N; choose N=1 or N=3 on very small AVR RAM.
On platforms where double is 32-bit, the calculation uses that precision.

## Fixed-configuration Arduino examples

- DividerStandard: 0..24 V to 0..3.25 V single-ended (3.3 V pins).
- DividerBiasedTwo: -5..+5 V to a unipolar ADC, two resistors and 2.5 V bias.
- DividerBiasedThree: -10..+10 V to 0.2..3.0 V, 2.048 V bias.
- DividerDifferential: -1..+7 V to near +/-1.024 V differential with 1.65 V AIN-
  and 2.048 V bias, both physical input pins 0..3.3 V.

All four sketches use only Serial.print / Serial.println and report the time
from the search start to the first callback (before printing any result).
The desktop demo
measures search time without serial output in the timed section:

```sh
g++ -std=c++11 -O2 -Wall -Wextra -Wpedantic -Isrc tests/test_eseries.cpp -o test_eseries
./test_eseries
g++ -std=c++11 -O2 -Wall -Wextra -Wpedantic -Isrc tests/test_voltage_divider.cpp -o test_voltage_divider
./test_voltage_divider
g++ -std=c++11 -O2 -Isrc tests/divider_demo.cpp -o divider_demo
./divider_demo
```

The tests compare bounded search to exhaustive enumeration for many option
sets and independently verify the corner formulas. The standard resistor
combination test suites also remain included. The Arduino examples were
compiled for the Nano ESP32. The stock ATmega328P toolchain lacks the C++
standard-library headers used by this library.

### Sample host performance (E96, 100 ohm to 100 kohm, top 10)

Measured with GCC -O2 on x86-64, no printing in the timed search:

| Example | Analytic intervals | Complete candidate evaluations | Time |
|---|---:|---:|---:|
| Standard | 289 | 96 | 0.030 ms |
| BiasedTwo | 289 | 129 | 0.065 ms |
| BiasedThree | 83521 | 133 | 11.974 ms |
| Differential | 83521 | 587 | 28.075 ms |

The actual counts depend on the input ranges, tolerances, mode and limits.
No claims about target-hardware elapsed time are made.

## SerialDivider

Open the `SerialDivider` example, set the serial monitor to 115200 baud and
enable a line ending. Send `?` to show the command list. Enter voltages in V
with a decimal point.

| Mode | Example command |
|---|---|
| Standard | `S 0 24 0 3.25` |
| Two resistors with bias | `B2 -5 5 0.1 3.2 2.5` |
| Three resistors with bias | `B3 -10 10 0.2 3.0 2.048` |
| Differential with automatic circuit selection | `D -1 7 -1.023 1.023 2.048 1.65` |

The first four numbers are input minimum, input maximum, ADC reading minimum,
and ADC reading maximum. `B2`, `B3`, and `D` take the external bias voltage
next. `D` also takes the fixed AIN- voltage. The sketch prints up to five
solutions with resistor values, nominal gain and offset, and the worst-case
reading and pin-voltage ranges. It uses the library defaults, including E96,
1% resistor tolerance, 0 to 3.3 V physical pin limits, and ideal bias and AIN-
voltages. Edit `VoltageDividerOptions` in the sketch to model different limits
or source tolerances.
