#include <unity.h>
#include "../../src/controller.h"
#include "../test_actuator/mock_actuator.h"

// ── Test-Konfiguration ────────────────────────────────────────
static const float         TARGET_HUM        = 80.0f;
static const float         HYSTERESIS        = 2.0f;   // Band: 78–82%
static const unsigned long FAN_ON_MS         = 1000UL; // kurze Zeiten für Tests
static const unsigned long FAN_CYCLE_MS      = 5000UL;
static const unsigned long SENSOR_TIMEOUT_MS = 3000UL;

static MockActuator fan;
static MockActuator humidifier;
static HysteresisController* ctrl;

void setUp() {
    fan.reset();
    humidifier.reset();
    ctrl = new HysteresisController(
        fan, humidifier,
        TARGET_HUM, HYSTERESIS,
        FAN_ON_MS, FAN_CYCLE_MS,
        SENSOR_TIMEOUT_MS
    );
}

void tearDown() {
    delete ctrl;
    ctrl = nullptr;
}

// ── Befeuchter: Hysterese-Tests ───────────────────────────────

void test_humidifier_turns_on_below_lower_threshold() {
    SensorReading r = {20.0f, 77.9f, true}; // unter 78% → AN
    ctrl->update(r, 0);
    TEST_ASSERT_TRUE(humidifier.isOn());
}

void test_humidifier_turns_off_above_upper_threshold() {
    // erst einschalten
    SensorReading low = {20.0f, 77.0f, true};
    ctrl->update(low, 0);
    TEST_ASSERT_TRUE(humidifier.isOn());

    // dann über Obergrenze
    SensorReading high = {20.0f, 82.1f, true}; // über 82% → AUS
    ctrl->update(high, 10);
    TEST_ASSERT_FALSE(humidifier.isOn());
}

void test_humidifier_holds_state_in_hysteresis_band() {
    // Befeuchter einschalten
    SensorReading low = {20.0f, 77.0f, true};
    ctrl->update(low, 0);
    TEST_ASSERT_TRUE(humidifier.isOn());

    // Messung im Band → Zustand halten (AN bleibt AN)
    SensorReading mid = {20.0f, 80.0f, true};
    ctrl->update(mid, 10);
    TEST_ASSERT_TRUE(humidifier.isOn());

    // Befeuchter ausschalten
    SensorReading high = {20.0f, 83.0f, true};
    ctrl->update(high, 20);
    TEST_ASSERT_FALSE(humidifier.isOn());

    // wieder im Band → Zustand halten (AUS bleibt AUS)
    ctrl->update(mid, 30);
    TEST_ASSERT_FALSE(humidifier.isOn());
}

void test_humidifier_on_at_exact_lower_boundary() {
    SensorReading r = {20.0f, 78.0f, true}; // genau auf Untergrenze → Band → halten
    ctrl->update(r, 0);
    TEST_ASSERT_FALSE(humidifier.isOn()); // Startzustand war AUS, bleibt AUS

    SensorReading below = {20.0f, 77.99f, true};
    ctrl->update(below, 10);
    TEST_ASSERT_TRUE(humidifier.isOn());
}

// ── Lüfter: Zyklus-Tests ─────────────────────────────────────

void test_fan_on_during_on_phase() {
    SensorReading r = {20.0f, 80.0f, true};
    ctrl->update(r, 0);
    TEST_ASSERT_TRUE(fan.isOn()); // t=0 → innerhalb FAN_ON_MS (1000ms)
}

void test_fan_off_after_on_phase() {
    SensorReading r = {20.0f, 80.0f, true};
    ctrl->update(r, 0);
    ctrl->update(r, 1500); // t=1500ms > FAN_ON_MS=1000ms → AUS
    TEST_ASSERT_FALSE(fan.isOn());
}

void test_fan_restarts_after_full_cycle() {
    SensorReading r = {20.0f, 80.0f, true};
    ctrl->update(r, 0);
    TEST_ASSERT_TRUE(fan.isOn());

    ctrl->update(r, 1500); // Pause-Phase
    TEST_ASSERT_FALSE(fan.isOn());

    ctrl->update(r, 5100); // neuer Zyklus gestartet → wieder AN
    TEST_ASSERT_TRUE(fan.isOn());
}

// ── Notabschaltung: Sensor-Timeout ───────────────────────────

void test_emergency_shutdown_after_timeout() {
    // Befeuchter und Lüfter einschalten
    SensorReading valid = {20.0f, 77.0f, true};
    ctrl->update(valid, 0);
    TEST_ASSERT_TRUE(humidifier.isOn());

    // Sensor fällt aus
    SensorReading invalid = {0.0f, 0.0f, false};
    ctrl->update(invalid, 3001); // > SENSOR_TIMEOUT_MS

    ControllerState state = ctrl->getState();
    TEST_ASSERT_TRUE(state.emergencyShutdown);
    TEST_ASSERT_FALSE(state.fanOn);
    TEST_ASSERT_FALSE(state.humidifierOn);
}

void test_no_emergency_within_timeout() {
    SensorReading valid   = {20.0f, 80.0f, true};
    SensorReading invalid = {0.0f,  0.0f,  false};

    ctrl->update(valid,   0);
    ctrl->update(invalid, 2999); // knapp unter Timeout

    ControllerState state = ctrl->getState();
    TEST_ASSERT_FALSE(state.emergencyShutdown);
}

void test_recovery_after_emergency_shutdown() {
    SensorReading valid   = {20.0f, 77.0f, true};
    SensorReading invalid = {0.0f,  0.0f,  false};

    ctrl->update(valid,   0);
    ctrl->update(invalid, 5000); // Notabschaltung

    TEST_ASSERT_TRUE(ctrl->getState().emergencyShutdown);

    // Sensor kommt zurück
    ctrl->update(valid, 6000);
    TEST_ASSERT_FALSE(ctrl->getState().emergencyShutdown);
    TEST_ASSERT_TRUE(humidifier.isOn()); // Feuchte 77% → wieder AN
}

// ── Test Runner ───────────────────────────────────────────────

int main(int argc, char **argv) {
    UNITY_BEGIN();

    // Befeuchter
    RUN_TEST(test_humidifier_turns_on_below_lower_threshold);
    RUN_TEST(test_humidifier_turns_off_above_upper_threshold);
    RUN_TEST(test_humidifier_holds_state_in_hysteresis_band);
    RUN_TEST(test_humidifier_on_at_exact_lower_boundary);

    // Lüfter
    RUN_TEST(test_fan_on_during_on_phase);
    RUN_TEST(test_fan_off_after_on_phase);
    RUN_TEST(test_fan_restarts_after_full_cycle);

    // Notabschaltung
    RUN_TEST(test_emergency_shutdown_after_timeout);
    RUN_TEST(test_no_emergency_within_timeout);
    RUN_TEST(test_recovery_after_emergency_shutdown);

    return UNITY_END();
}
