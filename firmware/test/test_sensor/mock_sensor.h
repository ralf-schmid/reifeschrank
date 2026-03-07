#pragma once

#include "../../src/sensor.h"

/**
 * Mock-Sensor für Unit-Tests.
 * Gibt vorprogrammierte Werte zurück, ohne echte Hardware zu benötigen.
 */
class MockSensor : public ISensor {
public:
    SensorReading nextReading = {20.0f, 75.0f, true};

    SensorReading read() override {
        return nextReading;
    }

    void setReading(float temp, float hum, bool valid = true) {
        nextReading = {temp, hum, valid};
    }
};
