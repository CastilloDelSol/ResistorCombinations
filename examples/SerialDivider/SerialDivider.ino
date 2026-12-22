#include <Arduino.h>
#include <VoltageDivider.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

using namespace resistor;

static void printHelp() {
    Serial.println(F("Voltage divider"));
    Serial.println(F("Send one command per line. All voltages are in V."));
    Serial.println();
    Serial.println(F("Mode  Circuit        Arguments"));
    Serial.println(F("S     Standard       inMin inMax"));
    Serial.println(F("B2    Biased two     inMin inMax bias"));
    Serial.println(F("B3    Biased three   inMin inMax bias"));
    Serial.println(F("D     Differential   inMin inMax bias ain-"));
    Serial.println();
    Serial.println(F("For custom ADC limits, insert adcMin adcMax after inMax."));
    Serial.println(F("The default ADC window uses 0 to 3.3 V, shifted by AIN- in D."));
    Serial.println(F("The model uses 1% resistor tolerance."));
    Serial.println();
    Serial.println(F("Trailing options"));
    Serial.println(F("Option      Default    Meaning"));
    Serial.println(F("E-series    E96        E6, E12, E24, E48, E96 or E192"));
    Serial.println(F("RTH=...     10000 ohm  Maximum Thevenin resistance"));
    Serial.println(F("IIN=...     1 mA       Maximum input current"));
    Serial.println(F("IBIAS=...   1 mA       Maximum bias current"));
    Serial.println(F("MARGIN=...  0%         Percent of ADC span reserved at each end (0 to <50)"));
    Serial.println();
    Serial.println(F("Examples"));
    Serial.println(F("B3 -10 10 2.048 E24 RTH=5000 IIN=1 IBIAS=0.5 MARGIN=5"));
    Serial.println(F("D -1 7 -1.023 1.023 2.048 1.65 MARGIN=5"));
}

static bool readNumber(const char*& args, double& value) {
    args += std::strspn(args, " \t");
    char* end;
    value = std::strtod(args, &end);
    if (args == end || !std::isfinite(value) || (*end && *end != ' ' && *end != '\t')) {
        return false;
    }
    args = end;
    return true;
}

static bool readDividerInput(const char*& args, VoltageDividerOptions& options) {
    constexpr unsigned maxValues = 6;
    double values[maxValues];
    unsigned count = 0;
    while (count < maxValues && readNumber(args, values[count])) ++count;

    const bool needsBias = options.topology != DividerTopology::Standard;
    const bool differential = options.topology == DividerTopology::Differential;
    const unsigned shortCount = 2 + needsBias + differential;
    const bool useDefaultAdcRange = count == shortCount;
    if (!useDefaultAdcRange && count != shortCount + 2) return false;

    options.uMeasMin = values[0];
    options.uMeasMax = values[1];
    const unsigned biasIndex = useDefaultAdcRange ? 2 : 4;
    if (needsBias) options.uBias = values[biasIndex];
    if (differential) options.uRef = values[biasIndex + 1];

    if (useDefaultAdcRange) {
        options.uAdcMin = options.uAdcPinMin - options.uRef;
        options.uAdcMax = options.uAdcPinMax - options.uRef;
    } else {
        options.uAdcMin = values[2];
        options.uAdcMax = values[3];
    }
    return true;
}

static bool readSearchOptions(const char* args, VoltageDividerOptions& options, double& marginPercent) {
    args += std::strspn(args, " \t");
    while (*args) {
        const char* next = args + std::strcspn(args, " \t");
        if (*args == 'E') {
            char* end;
            const long series = std::strtol(args + 1, &end, 10);
            if (end != next || series < 6 || series > 192) return false;
            options.series = static_cast<ESeries>(series);
            if (ESeriesRange::perDecade(options.series) == 0) return false;
        } else {
            const char* value = args + std::strcspn(args, "= \t");
            if (*value != '=') return false;
            ++value;
            double limit;
            if (!readNumber(value, limit) || value != next) return false;

            if (std::strncmp(args, "MARGIN=", 7) == 0) {
                if (limit < 0.0 || limit >= 50.0) return false;
                marginPercent = limit;
            } else if (limit <= 0.0) {
                return false;
            } else if (std::strncmp(args, "RTH=", 4) == 0) {
                options.rTheveninMax = limit;
            } else if (std::strncmp(args, "IIN=", 4) == 0) {
                options.iInputMax = limit / 1000.0;
            } else if (std::strncmp(args, "IBIAS=", 6) == 0) {
                options.iBiasMax = limit / 1000.0;
            } else {
                return false;
            }
        }
        args = next + std::strspn(next, " \t");
    }
    return true;
}

static void printCircuitResults(const VoltageDividerResult* results, unsigned first, unsigned count) {
    const auto& best = results[first];
    const bool hasBias = best.r2 > 0.0;
    const bool hasGround = best.r3 > 0.0;
    Serial.printf("\n%s%s\n", best.differential ? "Differential / " : "",
                  dividerTopologyToString(best.circuit));
    Serial.printf("%-2s %8s", "#", "R1 kOhm");
    if (hasBias) Serial.printf(" %8s", "R2 kOhm");
    if (hasGround) Serial.printf(" %8s", "R3 kOhm");
    Serial.printf(" %10s %9s %18s", "Gain", "Offset V", "ADC range (V)");
    if (best.differential) Serial.printf(" %18s", "Pin range (V)");
    Serial.printf(" %8s %8s", "Rth kOhm", "Iin mA");
    if (hasBias) Serial.printf(" %8s", "Ibias mA");
    Serial.println();

    for (unsigned i = first; i < count; ++i) {
        const auto& result = results[i];
        if (result.circuit != best.circuit) continue;
        Serial.printf("%-2u %8.3f", i + 1, result.r1 / 1000.0);
        if (hasBias) Serial.printf(" %8.3f", result.r2 / 1000.0);
        if (hasGround) Serial.printf(" %8.3f", result.r3 / 1000.0);
        Serial.printf(" %10.8f %9.6f %8.5f..%8.5f", result.gain, result.offset,
                      result.adcLowMin, result.adcHighMax);
        if (best.differential) Serial.printf(" %8.5f..%8.5f", result.adcPinWorstMin, result.adcPinWorstMax);
        Serial.printf(" %8.3f %8.4g", result.rTheveninWorstMax / 1000.0, result.iInputWorstA * 1000.0);
        if (hasBias) Serial.printf(" %8.4g", result.iBiasWorstA * 1000.0);
        Serial.println();
    }
}

static void printResults(const VoltageDividerResult* results, unsigned count) {
    Serial.println(F("R1 input, R2 bias, R3 ground. ADC, pin, Rth and currents are worst case."));
    for (unsigned i = 0; i < count; ++i) {
        const auto circuit = results[i].circuit;
        const bool alreadyPrinted = std::any_of(results, results + i, [circuit](const VoltageDividerResult& r) {
            return r.circuit == circuit;
        });
        if (!alreadyPrinted) printCircuitResults(results, i, count);
    }
}

static void handleCommand(char* line) {
    char* mode = line + std::strspn(line, " \t");
    if (!*mode) return;
    char* separator = mode + std::strcspn(mode, " \t");
    const char* args = *separator ? separator + 1 : separator;
    *separator = '\0';

    VoltageDividerOptions options;
    if (std::strcmp(mode, "S") == 0) {
        options.topology = DividerTopology::Standard;
    } else if (std::strcmp(mode, "B2") == 0) {
        options.topology = DividerTopology::BiasedTwo;
    } else if (std::strcmp(mode, "B3") == 0) {
        options.topology = DividerTopology::BiasedThree;
    } else if (std::strcmp(mode, "D") == 0) {
        options.topology = DividerTopology::Differential;
    } else {
        printHelp();
        return;
    }

    double marginPercent = 0.0;
    if (!readDividerInput(args, options)) {
        printHelp();
        return;
    }
    if (!readSearchOptions(args, options, marginPercent)) {
        Serial.println(F("Invalid search option. Use a supported E-series, positive limits and 0 <= MARGIN < 50."));
        printHelp();
        return;
    }

    const double adcSpan = options.uAdcMax - options.uAdcMin;
    const double marginV = adcSpan * (marginPercent / 100.0);
    options.uAdcMin += marginV;
    options.uAdcMax -= marginV;
    if (!(options.uAdcMin < options.uAdcMax) || !std::isfinite(adcSpan)) {
        Serial.println(F("Invalid ADC range after applying the margin."));
        return;
    }

    Serial.printf("\nE%u | Rth <= %.6g ohm | Iin <= %.6g mA | Ibias <= %.6g mA\n",
                  static_cast<unsigned>(options.series), options.rTheveninMax,
                  options.iInputMax * 1000.0, options.iBiasMax * 1000.0);
    Serial.printf("Input used %.6g .. %.6g V | ADC limits %.6g .. %.6g V\n",
                  options.uMeasMin, options.uMeasMax, options.uAdcMin, options.uAdcMax);
    if (marginPercent > 0.0) Serial.printf("ADC margin %.6g%% per end (%.6g V)\n", marginPercent, marginV);
    constexpr unsigned resultLimit = 5;
    VoltageDividerResult results[resultLimit];
    unsigned count = 0;
    const VoltageDivider divider;
    const auto search = divider.find<resultLimit>(options, [&](const VoltageDividerResult& result) {
        results[count++] = result;
    });
    if (count) printResults(results, count);
    Serial.printf("Status %s | Results %u\n", dividerStatusToString(search.status), count);
}

void setup() {
    Serial.begin(115200);
    printHelp();
}

void loop() {
    static char line[192];
    static std::size_t length = 0;
    static bool discardLine = false;

    for (int input = Serial.read(); input >= 0; input = Serial.read()) {
        if (input == '\n' || input == '\r') {
            if (discardLine) {
                printHelp();
            } else {
                line[length] = '\0';
                handleCommand(line);
            }
            length = 0;
            discardLine = false;
        } else if (!discardLine) {
            if (input == '\0' || length == sizeof(line) - 1) {
                discardLine = true;
            } else {
                line[length++] = static_cast<char>(input);
            }
        }
    }
}
