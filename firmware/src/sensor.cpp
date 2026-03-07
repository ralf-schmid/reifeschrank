#include "sensor.h"

#ifndef UNIT_TEST

#include <Arduino.h>
#include "../include/config.h"

DhtSensor::DhtSensor(uint8_t pin, uint8_t type)
    : _dht(pin, type), _lastReadMs(0)
{
    _lastReading = {0.0f, 0.0f, false};
}

void DhtSensor::begin() {
    _dht.begin();
}

SensorReading DhtSensor::read() {
    unsigned long now = millis();

    // DHT22 benötigt mindestens 2000ms zwischen Messungen
    if (now - _lastReadMs < SENSOR_READ_INTERVAL_MS) {
        return _lastReading;
    }
    _lastReadMs = now;

    float temp = _dht.readTemperature();
    float hum  = _dht.readHumidity();

    if (isnan(temp) || isnan(hum)) {
        _lastReading = {0.0f, 0.0f, false};
    } else {
        _lastReading = {temp, hum, true};
    }

    return _lastReading;
}

#endif // UNIT_TEST
