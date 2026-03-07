#ifndef UNIT_TEST

#include <Arduino.h>
#include "sensor.h"
#include "../include/config.h"

DhtSensor sensor(PIN_SENSOR, DHT_TYPE);

void setup() {
    Serial.begin(115200);
    sensor.begin();
    Serial.println("[Reifeschrank] Gestartet");
}

void loop() {
    SensorReading reading = sensor.read();

    if (!reading.valid) {
        Serial.println("[FEHLER] Sensor liefert keinen gültigen Wert!");
    } else {
        Serial.printf("[Sensor] Temperatur: %.1f °C | Luftfeuchtigkeit: %.1f %%\n",
                      reading.temperature, reading.humidity);
    }

    delay(SENSOR_READ_INTERVAL_MS);
}

#endif // UNIT_TEST
