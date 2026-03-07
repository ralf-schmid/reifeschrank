#ifndef UNIT_TEST

#include <Arduino.h>
#include "sensor.h"
#include "actuator.h"
#include "controller.h"
#include "../include/config.h"

DhtSensor            sensor(PIN_SENSOR, DHT_TYPE);
DigitalActuator      fan(PIN_FAN);
DigitalActuator      humidifier(PIN_HUMIDIFIER);
HysteresisController controller(
    fan, humidifier,
    TARGET_HUMIDITY_PCT,
    HYSTERESIS_HUMIDITY_PCT,
    FAN_ON_DURATION_MS,
    FAN_CYCLE_MS,
    SENSOR_TIMEOUT_MS
);

void setup() {
    Serial.begin(115200);
    sensor.begin();
    fan.begin();
    humidifier.begin();
    Serial.println("[Reifeschrank] Gestartet – Phase 3: Hysterese-Regler aktiv");
    Serial.printf("[Config] Ziel-Feuchte: %.0f%% +/-%.0f%% | Luefter: %lus AN / %lumin Zyklus\n",
                  TARGET_HUMIDITY_PCT,
                  HYSTERESIS_HUMIDITY_PCT,
                  FAN_ON_DURATION_MS / 1000UL,
                  FAN_CYCLE_MS / 60000UL);
}

void loop() {
    SensorReading   reading = sensor.read();
    ControllerState state   = controller.update(reading, millis());

    if (state.emergencyShutdown) {
        Serial.println("[ALARM] Sensor-Timeout - Notabschaltung aktiv!");
    } else if (!reading.valid) {
        Serial.println("[WARNUNG] Ungueltige Messung - warte auf gueltigen Wert...");
    } else {
        Serial.printf("[Sensor]  Temp: %.1f C | Feuchte: %.1f %%\n",
                      reading.temperature, reading.humidity);
        Serial.printf("[Regler]  Luefter: %s | Befeuchter: %s\n",
                      state.fanOn        ? "AN " : "AUS",
                      state.humidifierOn ? "AN " : "AUS");
    }

    delay(SENSOR_READ_INTERVAL_MS);
}

#endif // UNIT_TEST
