#pragma once

#include <stdint.h>
#include <stdbool.h>

/**
 * Messwert-Struktur, die vom Sensor zurückgegeben wird.
 * valid == false bedeutet, der Sensor hat keinen verwertbaren Wert geliefert.
 */
struct SensorReading {
    float temperature;   // °C
    float humidity;      // % relative Luftfeuchtigkeit
    bool  valid;         // true wenn Messung erfolgreich
};

/**
 * Sensor-Interface – ermöglicht Dependency Injection im Test.
 * Im Produktionscode wird DhtSensor verwendet, in Tests ein MockSensor.
 */
class ISensor {
public:
    virtual ~ISensor() = default;
    virtual SensorReading read() = 0;
};

#ifndef UNIT_TEST
#include <DHT.h>

/**
 * Konkreter DHT22-Sensor für den ESP32.
 */
class DhtSensor : public ISensor {
public:
    explicit DhtSensor(uint8_t pin, uint8_t type = DHT22);
    void begin();
    SensorReading read() override;

private:
    DHT _dht;
    unsigned long _lastReadMs;
    SensorReading _lastReading;
};
#endif // UNIT_TEST
