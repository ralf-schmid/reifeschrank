#include <unity.h>
#include "mock_actuator.h"

static MockActuator fan;
static MockActuator humidifier;

void setUp() {
    fan.reset();
    humidifier.reset();
}

void tearDown() {}

// ── Fan-Tests ─────────────────────────────────────────────────

void test_fan_starts_off() {
    TEST_ASSERT_FALSE(fan.isOn());
}

void test_fan_turn_on() {
    fan.setOn(true);
    TEST_ASSERT_TRUE(fan.isOn());
}

void test_fan_turn_off() {
    fan.setOn(true);
    fan.setOn(false);
    TEST_ASSERT_FALSE(fan.isOn());
}

void test_fan_toggle_sequence() {
    fan.setOn(true);
    TEST_ASSERT_TRUE(fan.isOn());
    fan.setOn(false);
    TEST_ASSERT_FALSE(fan.isOn());
    fan.setOn(true);
    TEST_ASSERT_TRUE(fan.isOn());
    TEST_ASSERT_EQUAL_INT(3, fan.callCount);
}

// ── Humidifier-Tests ──────────────────────────────────────────

void test_humidifier_starts_off() {
    TEST_ASSERT_FALSE(humidifier.isOn());
}

void test_humidifier_turn_on() {
    humidifier.setOn(true);
    TEST_ASSERT_TRUE(humidifier.isOn());
}

void test_humidifier_turn_off() {
    humidifier.setOn(true);
    humidifier.setOn(false);
    TEST_ASSERT_FALSE(humidifier.isOn());
}

void test_humidifier_independent_from_fan() {
    fan.setOn(true);
    TEST_ASSERT_TRUE(fan.isOn());
    TEST_ASSERT_FALSE(humidifier.isOn());

    humidifier.setOn(true);
    fan.setOn(false);
    TEST_ASSERT_FALSE(fan.isOn());
    TEST_ASSERT_TRUE(humidifier.isOn());
}

// ── Test Runner ───────────────────────────────────────────────

int main(int argc, char **argv) {
    UNITY_BEGIN();
    RUN_TEST(test_fan_starts_off);
    RUN_TEST(test_fan_turn_on);
    RUN_TEST(test_fan_turn_off);
    RUN_TEST(test_fan_toggle_sequence);
    RUN_TEST(test_humidifier_starts_off);
    RUN_TEST(test_humidifier_turn_on);
    RUN_TEST(test_humidifier_turn_off);
    RUN_TEST(test_humidifier_independent_from_fan);
    return UNITY_END();
}
