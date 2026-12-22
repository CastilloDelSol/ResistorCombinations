#include <Arduino.h>
#include <VoltageDivider.h>

#include <cmath>
#include <cstdlib>
#include <cstring>

using namespace resistor;

static void printHelp() {
    Serial.println(F("Send a divider command followed by a newline. All voltages are in V."));
    Serial.println(F("S  inMin inMax adcMin adcMax             e.g. S 0 24 0 3.25"));
    Serial.println(F("B2 inMin inMax adcMin adcMax bias        e.g. B2 -5 5 0.1 3.2 2.5"));
    Serial.println(F("B3 inMin inMax adcMin adcMax bias        e.g. B3 -10 10 0.2 3 2.048"));
    Serial.println(F("D  inMin inMax adcMin adcMax bias ain-   e.g. D -1 7 -1.023 1.023 2.048 1.65"));
    Serial.println(F("Default model: E96, 1% resistors, physical ADC pins 0 to 3.3 V."));
}

static bool readVoltage(const char*& args, double& value) {
    args += std::strspn(args, " \t");
    char* end;
    value = std::strtod(args, &end);
    if (args == end || !std::isfinite(value) || (*end && *end != ' ' && *end != '\t')) {
        return false;
    }
    args = end;
    return true;
}

static void printDivider(const resistor::VoltageDividerResult& result) {
    Serial.print(dividerTopologyToString(result.circuit));
    Serial.print(F("  R1=")); Serial.print(result.r1, 3);
    Serial.print(F("  R2=")); Serial.print(result.r2, 3);
    Serial.print(F("  R3=")); Serial.print(result.r3, 3);
    Serial.println(F(" ohm"));
    Serial.print(F("  Gain=")); Serial.print(result.gain, 8);
    Serial.print(F("  Offset=")); Serial.print(result.offset, 6);
    Serial.println(F(" V"));
    Serial.print(F("  ADC reading worst case: ")); Serial.print(result.adcLowMin, 6);
    Serial.print(F(" .. ")); Serial.print(result.adcHighMax, 6);
    Serial.println(F(" V"));
    Serial.print(F("  ADC pins worst case: ")); Serial.print(result.adcPinWorstMin, 6);
    Serial.print(F(" .. ")); Serial.print(result.adcPinWorstMax, 6);
    Serial.println(F(" V"));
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

    if (!readVoltage(args, options.uMeasMin) || !readVoltage(args, options.uMeasMax) ||
        !readVoltage(args, options.uAdcMin) || !readVoltage(args, options.uAdcMax) ||
        (options.topology != DividerTopology::Standard && !readVoltage(args, options.uBias)) ||
        (options.topology == DividerTopology::Differential && !readVoltage(args, options.uRef)) ||
        args[std::strspn(args, " \t")] != '\0') {
        printHelp();
        return;
    }

    Serial.println(F("R1 = input, R2 = bias, R3 = ground. A zero value marks an open branch."));
    const VoltageDivider divider;
    const auto search = divider.find<5>(options, printDivider);
    Serial.print(F("Status: ")); Serial.println(dividerStatusToString(search.status));
    Serial.print(F("Results: ")); Serial.println(static_cast<unsigned long>(search.count));
}

void setup() {
    Serial.begin(115200);
    printHelp();
}

void loop() {
    static char line[128];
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
