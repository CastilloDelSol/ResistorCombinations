#include <Arduino.h>
#include <ResistorCombinations.h>
#include <unity.h>

using namespace resistor;

namespace {

void checkEnumeration() {
    const Resistor parts[] = {{10}, {20}, {30}, {40}};
    const ResistorCombinations generator(parts);
    unsigned counts[5] = {};

    const ScanResult result = generator.forEach([&](const Combo& combo) {
        TEST_ASSERT_TRUE(combo.count >= 1 && combo.count <= 4);
        ++counts[combo.count];
    }, 0, 1000, 4, false);

    TEST_ASSERT_TRUE(result.status == Status::Ok);
    TEST_ASSERT_EQUAL_UINT(100, result.count);
    TEST_ASSERT_EQUAL_UINT(4, counts[1]);
    TEST_ASSERT_EQUAL_UINT(12, counts[2]);
    TEST_ASSERT_EQUAL_UINT(32, counts[3]);
    TEST_ASSERT_EQUAL_UINT(52, counts[4]);
}

void checkInventoryAndSorting() {
    const Resistor parts[] = {{10, 0, 0, 0.25, 2}, {100, 0, 0, 0.25, 0}};
    const ResistorCombinations generator(parts);
    unsigned emitted = 0;
    const ScanResult sizing = generator.forEachSorted(nullptr, 0, [&](const Combo&) {
        ++emitted;
    }, 0, 1000, 4);

    TEST_ASSERT_TRUE(sizing.status == Status::BufferTooSmall);
    TEST_ASSERT_EQUAL_UINT(3, sizing.count);
    TEST_ASSERT_EQUAL_UINT(0, emitted);

    const double expected[] = {5, 10, 20};
    ResistorCombinations::SortEntry workspace[3];
    const ScanResult result = generator.forEachSorted(workspace, [&](const Combo& combo) {
        TEST_ASSERT_TRUE(emitted < 3);
        TEST_ASSERT_DOUBLE_WITHIN(1e-10, expected[emitted], combo.result);
        ++emitted;
    }, 0, 1000, 4);

    TEST_ASSERT_TRUE(result.status == Status::Ok);
    TEST_ASSERT_EQUAL_UINT(3, result.count);
    TEST_ASSERT_EQUAL_UINT(3, emitted);
}

void checkNearestWithPowerFilter() {
    const Resistor parts[] = {{1, 0.1, 15, 0.25, 4}, {1}};
    const ResistorCombinations generator(parts);
    SearchOptions options;
    options.targetResistance = 1;
    options.minPowerW = 1;
    options.maxResistors = 4;

    const ComboType expected[] = {ComboType::SeriesParallelPairs,
                                  ComboType::ParallelSeriesPairs};
    unsigned emitted = 0;
    const ScanResult result = generator.findClosest<2>(options, [&](const Combo& combo) {
        TEST_ASSERT_TRUE(emitted < 2);
        TEST_ASSERT_TRUE(combo.type == expected[emitted]);
        TEST_ASSERT_EQUAL_UINT(4, combo.count);
        TEST_ASSERT_TRUE(combo.hasPowerRating());
        TEST_ASSERT_DOUBLE_WITHIN(1e-10, 1, combo.result);
        TEST_ASSERT_DOUBLE_WITHIN(1e-10, 1, combo.maxPowerW);
        TEST_ASSERT_DOUBLE_WITHIN(1e-10, 1, combo.maxCurrentA);
        TEST_ASSERT_DOUBLE_WITHIN(1e-10, 1, combo.maxVoltageV);
        TEST_ASSERT_DOUBLE_WITHIN(1e-10, 0.05, combo.tolPercent);
        TEST_ASSERT_DOUBLE_WITHIN(1e-10, 15, combo.tempcoPPM);
        ++emitted;
    });

    TEST_ASSERT_TRUE(result.status == Status::Ok);
    TEST_ASSERT_EQUAL_UINT(2, result.count);
    TEST_ASSERT_EQUAL_UINT(2, emitted);
}

void checkInvalidOptions() {
    const Resistor parts[] = {{1}};
    const ResistorCombinations generator(parts);
    const ScanResult result = generator.findClosest(0, [](const Combo&) {
        TEST_FAIL_MESSAGE("Invalid search emitted a combination");
    });

    TEST_ASSERT_TRUE(result.status == Status::InvalidOptions);
    TEST_ASSERT_EQUAL_UINT(0, result.count);
}

} // namespace

void setup() {}

void loop() {
    // Repeat so a runner that attaches after the USB port reappears sees a full report.
    delay(2000);
    UNITY_BEGIN();
    RUN_TEST(checkEnumeration);
    RUN_TEST(checkInventoryAndSorting);
    RUN_TEST(checkNearestWithPowerFilter);
    RUN_TEST(checkInvalidOptions);
    UNITY_END();
}
