#include <Arduino.h>
#include <ResistorNetworks.h>

#include <cmath>
#include <cstdlib>
#include <cstring>

using namespace resistor;
using resistor::Resistor;

constexpr double tol_percent = 1.0;   // %
constexpr double tc_ppm      = 100.0; // ppm/K (assumed)
constexpr double power_w     = 0.25;  // W

const Resistor resistors[] = {
    // Ohm     Tolerance    Tempco  Power    Quantity
    {   1.95,  tol_percent, tc_ppm, power_w, 4 },
    {   2.61,  tol_percent, tc_ppm, power_w, 4 },
    {      3,  tol_percent, tc_ppm, power_w, 1 },
    {    4.2,  tol_percent, tc_ppm, power_w, 1 },
    {     10,  tol_percent, tc_ppm, power_w, 1 },
    {     42,  tol_percent, tc_ppm, power_w, 1 },
    {   42.5,  tol_percent, tc_ppm, power_w, 1 },
    {     60,  tol_percent, tc_ppm, power_w, 4 },
    {    100,  tol_percent, tc_ppm, power_w, 4 },
    {    109,  tol_percent, tc_ppm, power_w, 3 },
    {    120,  tol_percent, tc_ppm, power_w, 2 },
    {    150,  tol_percent, tc_ppm, power_w, 1 },
    {    180,  tol_percent, tc_ppm, power_w, 4 },
    {    220,  tol_percent, tc_ppm, power_w, 4 },
    {    300,  tol_percent, tc_ppm, power_w, 1 },
    {    330,  tol_percent, tc_ppm, power_w, 4 },
    {    460,  tol_percent, tc_ppm, power_w, 3 },
    {    560,  tol_percent, tc_ppm, power_w, 3 },
    {    670,  tol_percent, tc_ppm, power_w, 1 },
    {    740,  tol_percent, tc_ppm, power_w, 3 },
    {   1000,  tol_percent, tc_ppm, power_w, 4 },
    {   1100,  tol_percent, tc_ppm, power_w, 3 },
    {   1950,  tol_percent, tc_ppm, power_w, 1 },
    {   2200,  tol_percent, tc_ppm, power_w, 1 },
    {   5000,  tol_percent, tc_ppm, power_w, 1 },
    {   5100,  tol_percent, tc_ppm, power_w, 2 },
    {   8100,  tol_percent, tc_ppm, power_w, 1 },
    {  10000,  tol_percent, tc_ppm, power_w, 4 },
    {  12000,  tol_percent, tc_ppm, power_w, 1 },
    {  17700,  tol_percent, tc_ppm, power_w, 1 },
    {  21300,  tol_percent, tc_ppm, power_w, 1 },
    {  38000,  tol_percent, tc_ppm, power_w, 1 },
    {  46200,  tol_percent, tc_ppm, power_w, 3 },
    { 160000,  tol_percent, tc_ppm, power_w, 1 },
    { 220000,  tol_percent, tc_ppm, power_w, 1 },
    {1000000,  tol_percent, tc_ppm, power_w, 1 }
};

static const ResistorNetworks generator(resistors);
constexpr int maxResistorCount = 4;
constexpr std::size_t resultLimit = 10;
constexpr char commandHelp[] = "Send R<ohms> N<max resistors> (1-4), for example R13000 N4.";

static void printClosest(const Combo& c, double target) {
    const double delta = c.result - target;
    Serial.printf("%-24s %-2u %12.3f %12.3f %12.3f %12.3f %15.3f %+12.6f %+12.6f %10.5f %10.3f %10.4f\n",
                  formulaToString(c.type, c.count), static_cast<unsigned>(c.count),
                  c.r1.value, c.r2.value, c.r3.value, c.r4.value, c.result,
                  delta, 100.0 * (delta / target), c.tolPercent, c.tempcoPPM, c.maxPowerW);
}

static void findClosest(double target, std::size_t maxParts) {
    Serial.printf("Searching for the %u closest combinations to %.3f ohm using up to %u resistors...\n",
                  static_cast<unsigned>(resultLimit), target, static_cast<unsigned>(maxParts));

    Combo matches[resultLimit];
    std::size_t count = 0;
    const unsigned long searchStarted = millis();
    const ScanResult result = generator.findClosest<resultLimit>(target, [&](const Combo& combo) {
        matches[count++] = combo;
    }, maxParts);
    const double elapsedSeconds = (millis() - searchStarted) / 1000.0;

    if (!result) {
        Serial.printf("Search failed (%s) after %.3f s.\n", statusToString(result.status), elapsedSeconds);
        return;
    }

    Serial.printf("%-24s %-2s %12s %12s %12s %12s %15s %12s %12s %10s %10s %10s\n",
                  "Formula", "N", "R1(ohm)", "R2(ohm)", "R3(ohm)", "R4(ohm)",
                  "Result(ohm)", "Delta(ohm)", "Delta(%)", "Tol(%)", "TC(ppm/C)", "Pmax(W)");
    for (std::size_t i = 0; i < count; ++i) {
        printClosest(matches[i], target);
    }
    Serial.printf("Results %u\n", static_cast<unsigned>(count));
    Serial.printf("Search finished in %.3f s.\n", elapsedSeconds);
}

static void handleCommand(const char* line) {
    const char* command = line + std::strspn(line, " \t");
    if (*command == '\0') return;
    if (*command != 'R' && *command != 'r') {
        Serial.println(commandHelp);
        return;
    }

    char* resistanceEnd;
    const double target = std::strtod(command + 1, &resistanceEnd);
    const char* countField = resistanceEnd + std::strspn(resistanceEnd, " \t");
    if (resistanceEnd == command + 1 || !std::isfinite(target) || target <= 0.0 ||
        (*countField != 'N' && *countField != 'n')) {
        Serial.println(commandHelp);
        return;
    }

    char* countEnd;
    const long maxParts = std::strtol(countField + 1, &countEnd, 10);
    countEnd += std::strspn(countEnd, " \t");
    if (maxParts < 1 || maxParts > maxResistorCount || *countEnd != '\0') {
        Serial.println(commandHelp);
        return;
    }

    findClosest(target, static_cast<std::size_t>(maxParts));
}

void setup() {
    Serial.begin(115200);
    Serial.println(commandHelp);
}

void loop() {
    static char line[64];
    static std::size_t length = 0;
    static bool discardLine = false;

    for (int input = Serial.read(); input >= 0; input = Serial.read()) {
        if (input == '\n' || input == '\r') {
            if (discardLine) {
                Serial.println(commandHelp);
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
