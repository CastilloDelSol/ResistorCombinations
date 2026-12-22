# ResistorNetworks v0.8.0

Header-only C++11 library designed for ESP32 / Arduino and desktop C++.
Enumerates one to four resistors in all two-terminal series/parallel
topologies. Computes nominal resistance, effective TCR, RSS tolerance,
power limit and its corresponding voltage/current. Also synthesizes E-series
voltage dividers under the specified DC limits and tolerances.

## New in v0.8.0

Include `<ResistorNetworks.h>` and use `resistor::ResistorNetworks` to search
resistor combinations. The header also exposes the voltage divider API and
the E6–E192 preferred numbers. See [VoltageDivider.md](VoltageDivider.md)
for the divider examples, search and accuracy assumptions.

## New in v0.6.0

- API, engineering units, public types, double precision, topology generation,
  stock limits and exact tie rules are retained.
- First-stage nominal-only computation uses direct, canonical formulas. No
  Combo copy, RSS hypot, TCR calculation, or voltage/current calculation for
  rejected candidates.
- A separate, lazy power-only evaluator is called only when a positive
  minimum-power filter is relevant. Unknown ratings still fail such a filter.
- Nearest selection rejects candidates that cannot beat the current worst
  of the top N before doing the power evaluation or binary insertion.
- Full electrical properties are evaluated only for emitted candidates.
- Full sorted listing appends packed sort keys and uses an in-place, iterative
  heapsort, O(k log k) worst-case time, O(1) extra sorting space. The exact
  original enumeration tie order is reconstructed from the compact keys.
- The PerformanceBenchmark sketch times search and counting without serial
  output in the timed blocks, and compares an isolated float/double arithmetic
  kernel. The library itself continues to use double.
- Numeric errors in **nominal** evaluation are still reported throughout
  enumeration, even outside the requested range. Metadata of discarded
  candidates is intentionally not evaluated; overflow in their unused
  derived quantities no longer triggers an error. A numeric error during
  materialization can occur after earlier callbacks have run.

No new dynamic allocation or extra caller workspace. On the host, a SortEntry
is still 16 bytes, and the same workspace may be reused. No change to sketches
is required for normal inputs.

## Changes in v0.5.0
- Resistor input and public fields use engineering units: ohms, percent,
  ppm/K, watts, and available stock quantity.
- Each candidate respects the actual available quantity per catalogue entry.
- Quantity is a size_t integer; 0 means unavailable, and Resistor::Unlimited
  means no limit. Default quantity is Unlimited for backward compatibility.
- Existing listing, nearest search, power filtering, and callbacks are retained.

**Migration warning:** v0.4.0 and older used relative fractional inputs for
tolerance and TCR. Update every initializer and input assignment:
`{1.0, 0.001, 15e-6, 0.25}` becomes `{1.0, 0.1, 15, 0.25, 4}`
for four available parts. The old fields tol and tempco are now named
tolPercent and tempcoPPM. Combo output units remain unchanged.

Introduced in v0.4.0:
- Four-part networks, including both balanced 2x2 configurations.
- Recursive, packed expression tree used by the electrical evaluator.
- Optional per-resistor continuous power rating and minimum power filter.
- SearchOptions for a target, allowed power, range, part count and repetition.
- Sort keys remain 16 bytes on the tested ABI, with four packed indices.
- Existing positional/callback API remains supported; default maximum is 3
  for backward compatibility. Select 4 explicitly.

## Arduino installation

Install the ZIP via Sketch > Include Library > Add .ZIP Library and open one
of the ResistorNetworks examples. Select your ESP32 board and set the
serial monitor to 115200 baud. Native USB serial needs the board's applicable
USB configuration.

Examples:
- **SerialListing**: original 27-type catalogue, filtered and sorted listing.
- **Closest**: original catalogue, ten closest nominal resistances to 9500 ohm.
- **PowerSearch**: four 1-ohm / 0.25-W resistors, minimum power 1 W.
- **PerformanceBenchmark**: 34 inventory types, nearest top 10, range count,
  and float/double nominal-kernel timings. Prints results after measurement.
- **SerialClosest** uses the Greenfield inventory. Send `R13000 N4` to find
  the ten nearest combinations to 13 kΩ using up to four resistors.
- **SerialDivider** finds E96 voltage dividers from input and ADC ranges sent
  over serial. Start with `S 0 24 0 3.25` or see the
  [other serial commands](VoltageDivider.md#serialdivider).

For `SerialClosest` and `SerialDivider`, enable a line ending in the monitor.

The first two examples intentionally preserve the original catalogue with no
power ratings (shown as nan); do not infer unspecified part ratings.

## PlatformIO installation

Add the GitHub tag to `lib_deps` in your project's `platformio.ini`.

```ini
lib_deps = https://github.com/CastilloDelSol/ResistorNetworks.git#v0.8.0
```

## Quick start: the shunt example

```cpp
#include <ResistorNetworks.h>
using namespace resistor;

static const Resistor parts[] = {{1.0, 0.1, 15, 0.25, 4}};
static const ResistorNetworks generator(parts);

void setup() {
    Serial.begin(115200);
    delay(1500);

    SearchOptions options;
    options.targetResistance = 1.0;
    options.minPowerW = 1.0;
    options.maxResistors = 4;
    options.allowRepeated = true;

    const auto result = generator.findClosest(options, [](const Combo& c) {
        Serial.printf("%s R=%.4f ohm Pmax=%.3f W Imax=%.3f A Umax=%.3f V\n",
            formulaToString(c.type, c.count), c.result, c.maxPowerW,
            c.maxCurrentA, c.maxVoltageV);
    });
    Serial.printf("%s: %u results\n", statusToString(result.status),
                  static_cast<unsigned>(result.count));
}
void loop() {}
```

Four matching combinations have at least 1 W ideal power capacity:
both 1-ohm balanced 2x2 networks, the all-parallel 0.25-ohm network, and the
all-series 4-ohm network. The balanced 1-ohm networks rank first.
The nominal 1 W capability constitutes no design margin.

## API

The generator borrows the catalogue by pointer and count, or fixed-array
reference. Keep it alive and unchanged through the scan and all callbacks.
There is no heap allocation, std::vector, iostream or exception in the core.

```cpp
ResistorNetworks generator(parts);
ResistorNetworks other(pointer, count);

generator.forEach(printCombo, rMin, rMax, maxResistors, allowRepeated, minPowerW);
generator.forEachSorted(workspace, printCombo, rMin, rMax, maxResistors,
                        allowRepeated, minPowerW);
generator.findClosest(target, printCombo, maxResistors, allowRepeated);
generator.findClosest(options, printCombo);
generator.findClosest<5>(options, printCombo);
```

Optional defaults:
- nominal range [0, infinity], inclusive
- maxResistors = 3 (allowed 1..4)
- allowRepeated = true
- minPowerW = 0 (disabled)
- N = 10 nearest results, customizable at compile time.

SearchOptions:
```cpp
double targetResistance = 0.0; // required positive finite value
double minPowerW = 0.0;
size_t maxResistors = 3;
bool allowRepeated = true;
double rMin = 0.0;
double rMax = std::numeric_limits<double>::infinity();
```

Nearest ranking: absolute nominal error in ohms, then fewer components on an
exact calculated tie, then original enumeration order. The power requirement
is a hard filter, not a ranking criterion. The callback receives a temporary
const Combo&; do not retain its reference. ScanResult contains Status and count;
nearest count = emitted results, including fewer than N when eligible
solutions are scarce. No nearest or sorted callback is emitted if the initial
enumeration fails. A numeric error during full property evaluation can occur
after prior output; discarded candidates' derived quantities are not checked.

forEach streams immediately in generation order. forEachSorted appends
compact keys into caller-supplied workspace, sorts them in place in ascending
nominal order, then reconstructs each Combo and invokes the callback. If the buffer is too
small, no callback runs and BufferTooSmall gives the required capacity.
A zero capacity/null buffer can be used to count required entries.
Each catalogue entry has its own quantity. If allowRepeated is true, the
entry may be used at most quantity times in a candidate. If false, at most
one copy per catalogue entry can be used, even if quantity is larger.
Quantity 0 always excludes the entry. Each sorted multiset is checked against
stock before generating its interchangeable topology permutations. Inventory
is not consumed by a scan: returned candidates are alternative solutions.
Duplicate list entries remain distinct inventory identities; consolidate
identical part types into one entry when appropriate.

```cpp
const Resistor resistors[] = {
    {1.0,   0.1, 15, 0.25, 4},  // four available
    {100.0, 0.1, 15, 0.25, 1},  // only one
    {220.0, 0.1, 15, 0.25, 0},  // unavailable
    {470.0, 0.1, 15, 0.25, Resistor::Unlimited}
};
```

Quantities may exceed four; the separate maxResistors option still limits
each candidate to at most four used components.

## Power and limits

Resistor constructor arguments:
1. nominal value in ohms (positive finite)
2. tolerance in percent (0.1 = 0.1%; finite, 0 <= tolerance < 100)
3. signed temperature coefficient in ppm/K (15 = 15 ppm/K)
4. available continuous dissipation in watts (nonnegative finite or NaN)
5. available physical copies (size_t, default Resistor::Unlimited)

Unspecified fourth argument defaults to NaN (unknown). If any used resistor
has an unknown rating, the network's rating and derived limits are unknown.
A strictly positive minPowerW rejects unknown and insufficient ratings.
A zero rating is explicitly zero allowable dissipation, distinct from unknown.

For a series pair, power fractions/sensitivity weights are
w1=R1/(R1+R2), w2=R2/(R1+R2). For a parallel pair the weights are reversed.
The combined power limit is min(P1max/w1, P2max/w2); this rule is recursively
applied to the expression tree. The signed TCR is w1*TCR1+w2*TCR2 and the
RSS tolerance in percent is hypot(w1*tol1, w2*tol2). RSS is a first-order estimate
assuming independent variations, not a guaranteed worst-case tolerance.

Combo retains type, count, r1, r2, r3, result, tolPercent and tempcoPPM.
New fields: r4, topology, maxPowerW, maxCurrentA, maxVoltageV.
hasPowerRating() identifies known network ratings. Voltage and current limits
are calculated solely from nominal resistance and the power limit:
Imax=sqrt(Pmax/R), Umax=sqrt(Pmax*R).

IMPORTANT: This is nominal steady-state electrical sizing. The caller must
supply usable derated ratings for actual ambient conditions, mounting, PCB
copper, mutual heating, etc. Independent maximum working voltages, surge and
pulse limits, self-heating, tolerance extremes, and thermal coupling are not
modeled. Do not treat equality to the calculated rating as a design margin.

## Expression tree and enumeration

Combo::topology contains the packed binary prefix expression. Low nibble
comes first: 1..4 = corresponding R1..R4, 5 = series binary node,
6 = parallel binary node, 0 = end. Four leaves require at most seven tokens.
The generic recursive evaluator operates on this expression, independent of
the enum. Enumeration is specialized to canonical one-through-four-part
series/parallel shapes, not a fully arbitrary-N generator. No bridges or
other non-series-parallel circuits are enumerated.

For n=4 the five root-series forms and their dual root-parallel forms are:

| Type | Formula |
|---|---|
| Series | R1+R2+R3+R4 |
| Parallel | R1||R2||R3||R4 |
| SeriesParallelPair | R1+R2+(R3||R4) |
| ParallelSeriesPair | R1||R2||(R3+R4) |
| SeriesParallelPairs | (R1||R2)+(R3||R4) |
| ParallelSeriesPairs | (R1+R2)||(R3+R4) |
| SeriesParallelTriple | R1+(R2||R3||R4) |
| ParallelSeriesTriple | R1||(R2+R3+R4) |
| SeriesParallelSeries | R1+(R2||(R3+R4)) |
| ParallelSeriesParallel | R1||(R2+(R3||R4)) |

formulaToString(type,count) gives the symbolic expression referring to the
four Resistor fields; typeToString returns the topology name.
Identical interchangeable permutations are not repeated. Equal nominal
results from different topologies are retained.

With four distinct catalogue entries and repetition disabled, 52 distinct
four-part arrangements, 100 cumulative arrangements (1..4 parts).
With 27 types and repetition enabled: 27 singles, 756 pairs,
27,720 triples, 1,232,280 quadruples = 1,260,783 total before filtering.

## Memory and performance

SortEntry uses a double nominal resistance and a packed 64-bit key (four
14-bit catalogue indices, four type bits and two count bits). Typically
16 bytes, verified by the host tests. Thus nearest top 10 retains 160 bytes
of compact keys plus local variables. Sorted and nearest modes support at
most 16,384 catalogue entries (previous version supported 65,536). This
keeps the keys compact after adding a fourth index. Public SortEntry index,
type and count are accessor methods rather than the old fields.
Streaming does not impose this compact-key limit.

Nearest selection uses binary insertion into an array of N compact keys
after checking the current worst rank. It still enumerates every eligible
topology; no heuristic truncation or nominal quantization is performed.
Range or rank rejection precedes full electrical evaluation. Sorted listing
uses O(k log k) worst-case in-place sorting, with 16 bytes per matching result.
For the 34-type benchmark catalogue, 2,743,224 candidates are considered
and 150,353 are in [7400,12000] ohms; sorting the entire range needs
2,405,648 bytes of caller workspace (about 2.29 MiB). Use nearest mode or
unsorted streaming if that memory is unavailable. Count-only scanning requires
no workspace. Unfiltered streaming still evaluates all output metadata and
may do extra nominal work compared with v0.5.0; serial output can dominate.

Host sample benchmark (x86-64, GCC -O2; no console output during timed
searches; both versions run with the same inventory and benchmark program):

| Operation | v0.5.0 | v0.6.0 |
|---|---:|---:|
| Closest 10 to 9500 ohms | 0.267 s | 0.039 s |
| Count [7400,12000] ohms | 0.249 s | 0.021 s |
| Sorted [7400,12000] ohms, no serial | 1.047 s | 0.057 s |
| Count all 1–4-part candidates | 0.265 s | 0.027 s |

These are single host timings, not guaranteed rates or ESP32 results. Timings
are hardware/compiler dependent. The example benchmark permits measurement
on real ESP32 hardware; do not run long scans in a time-critical control task.

## Build and verification

```sh
g++ -std=c++11 -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Wpedantic \
    -Isrc tests/test.cpp -o resistor_tests
./resistor_tests
g++ -std=c++11 -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Wpedantic \
    -Isrc tests/test_power.cpp -o resistor_power_tests
./resistor_power_tests
g++ -std=c++11 -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Wpedantic \
    -Isrc tests/test_inventory.cpp -o resistor_inventory_tests
./resistor_inventory_tests
g++ -std=c++11 -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Wpedantic \
    -Isrc tests/test_lazy.cpp -o resistor_lazy_tests
./resistor_lazy_tests
g++ -std=c++11 -fno-exceptions -fno-rtti -O2 -Isrc tests/benchmark.cpp -o resistor_benchmark
./resistor_benchmark
g++ -std=c++11 -fno-exceptions -fno-rtti -O2 -Isrc tests/power_demo.cpp -o power_demo
./power_demo
```

Other desktop examples: tests/main.cpp, tests/closest.cpp (printf).
Original tests pass with maximum 4 now valid; new tests independently verify
all four-part formulas, numerical derivatives/power fractions, unknown
ratings, limits, filtering, stable sorted output, nearest ranking, exact
counts, both balanced shunt configurations and packed indices. Additional
inventory tests cover stock zero, finite 1–5, explicit/default unlimited,
strict no-reuse mode, engineering units and full-reference stock-filtered
streaming, sorted and nearest results.
Additional lazy-evaluation tests cover identical-value inventory identities,
exact tie ordering, zero and unknown ratings, positive power filters, nearest
N=1 and N=10, range-only counting and insufficient workspaces, and nominal
overflow. The optional tests/compare_v05.cpp can compare against the original
v0.5.0 header, provided via RESISTOR_V05_HEADER as described at the top
of that file. It verified all 150,353 sorted outputs from the 34-type
catalogue and 12 closest searches at four targets and three power limits,
including exact packed key order, all public fields and NaN ratings.
The new Arduino benchmark also compiled and ran on the host with a minimal
Arduino API stub. Actual ESP32 cross-compilation and hardware timings remain
unverified.
