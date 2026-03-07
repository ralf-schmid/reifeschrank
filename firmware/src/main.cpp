#ifndef UNIT_TEST

#include <Arduino.h>
#include "sensor.h"
#include "actuator.h"
#include "controller.h"
#include "config_store.h"
#include "serial_handler.h"

DhtSensor       sensor(PIN_SENSOR, DHT_TYPE);
DigitalActuator fan(PIN_FAN);
DigitalActuator humidifier(PIN_HUMIDIFIER);
ConfigStore     store;
RuntimeConfig   cfg;

// Controller wird nach dem Laden der Config aus NVS initialisiert
HysteresisController* controller = nullptr;
SerialHandler*        serialHandler = nullptr;

void setup() {
    Serial.begin(115200);
    sensor.begin();
    fan.begin();
    humidifier.begin();

    store.begin();
    cfg = store.load();

    controller    = new HysteresisController(
        fan, humidifier,
        cfg.targetHumidity,
        cfg.humidityHysteresis,
        cfg.fanOnDurationMs,
        cfg.fanCycleMs,
        SENSOR_TIMEOUT_MS
    );
    serialHandler = new SerialHandler(cfg, store);

    Serial.println("[Reifeschrank] Gestartet – Phase 4: NVS-Konfiguration aktiv");
    char buf[256];
    formatConfig(cfg, buf, sizeof(buf));
    Serial.println(buf);
    Serial.println("[Config] Befehle: GET | SET HUM x | SET HYST x | SET FAN_ON x | SET FAN_CYCLE x | RESET");
}

void loop() {
    serialHandler->poll();

    // Regler-Parameter bei Änderung per Serial aktualisieren
    controller->setTargetHumidity(cfg.targetHumidity);
    controller->setHumidityHysteresis(cfg.humidityHysteresis);
    controller->setFanCycle(cfg.fanOnDurationMs, cfg.fanCycleMs);

    SensorReading   reading = sensor.read();
    ControllerState state   = controller->update(reading, millis());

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
