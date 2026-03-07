#include <unity.h>
#include "mock_sensor.h"

static MockSensor sensor;

void setUp() {
    // Standardwerte vor jedem Test zurücksetzen
    sensor.setReading(20.0f, 75.0f, true);
}

void tearDown() {}

// ── Tests ─────────────────────────────────────────────────────

void test_sensor_returns_valid_reading() {
    sensor.setReading(12.5f, 80.0f);
    SensorReading r = sensor.read();

    TEST_ASSERT_TRUE(r.valid);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 12.5f, r.temperature);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 80.0f, r.humidity);
}

void test_sensor_invalid_reading() {
    sensor.setReading(0.0f, 0.0f, false);
    SensorReading r = sensor.read();

    TEST_ASSERT_FALSE(r.valid);
}

void test_sensor_temperature_boundary_values() {
    // Untere Grenze: Gefrierpunkt
    sensor.setReading(0.0f, 50.0f);
    SensorReading r = sensor.read();
    TEST_ASSERT_TRUE(r.valid);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, r.temperature);

    // Obere Grenze: 40°C (max DHT22)
    sensor.setReading(40.0f, 50.0f);
    r = sensor.read();
    TEST_ASSERT_TRUE(r.valid);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 40.0f, r.temperature);
}

void test_sensor_humidity_boundary_values() {
    sensor.setReading(20.0f, 0.0f);
    SensorReading r = sensor.read();
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, r.humidity);

    sensor.setReading(20.0f, 100.0f);
    r = sensor.read();
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.0f, r.humidity);
}

// ── Test Runner ───────────────────────────────────────────────

int main(int argc, char **argv) {
    UNITY_BEGIN();
    RUN_TEST(test_sensor_returns_valid_reading);
    RUN_TEST(test_sensor_invalid_reading);
    RUN_TEST(test_sensor_temperature_boundary_values);
    RUN_TEST(test_sensor_humidity_boundary_values);
    return UNITY_END();
}
