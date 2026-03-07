#ifndef UNIT_TEST

#include <Arduino.h>
#include "sensor.h"
#include "actuator.h"
#include "../include/config.h"

DhtSensor        sensor(PIN_SENSOR, DHT_TYPE);
DigitalActuator  fan(PIN_FAN);
DigitalActuator  humidifier(PIN_HUMIDIFIER);

void setup() {
    Serial.begin(115200);
    sensor.begin();
    fan.begin();
    humidifier.begin();
    Serial.println("[Reifeschrank] Gestartet – Phase 2: Sensoren & Aktoren aktiv");
}

void loop() {
    SensorReading reading = sensor.read();

    if (!reading.valid) {
        Serial.println("[FEHLER] Sensor liefert keinen gültigen Wert!");
        fan.setOn(false);
        humidifier.setOn(false);
        delay(SENSOR_READ_INTERVAL_MS);
        return;
    }

    Serial.printf("[Sensor] Temp: %.1f °C | Feuchte: %.1f %% | Lüfter: %s | Befeuchter: %s\n",
                  reading.temperature,
                  reading.humidity,
                  fan.isOn()        ? "AN" : "AUS",
                  humidifier.isOn() ? "AN" : "AUS");

    delay(SENSOR_READ_INTERVAL_MS);
}

#endif // UNIT_TEST
