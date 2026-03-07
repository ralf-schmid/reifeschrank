#ifndef UNIT_TEST

#include <Arduino.h>
#include "sensor.h"
#include "actuator.h"
#include "controller.h"
#include "config_store.h"
#include "serial_handler.h"
#include "web_server.h"
#include "telegram.h"
#include "../include/wifi_config.h"
#include "../include/config.h"

DhtSensor       sensor(PIN_SENSOR, DHT_TYPE);
DigitalActuator fan(PIN_FAN);
DigitalActuator humidifier(PIN_HUMIDIFIER);
ConfigStore     store;
RuntimeConfig   cfg;

HysteresisController* controller    = nullptr;
SerialHandler*        serialHandler = nullptr;
WebServerHandler*     webServer     = nullptr;

// ── Telegram-Alarmierung ─────────────────────────────────────
// Zeitstempel des jeweils letzten gesendeten Alarms pro Typ.
// 0 = noch kein Alarm gesendet → nächste Auslösung meldet sofort.
static unsigned long alertSentAt[ALERT_COUNT] = {0};

void checkAlerts(const SensorReading& reading, const ControllerState& state,
                 const RuntimeConfig& c) {
    unsigned long now = millis();

    // Sendet Alarm wenn Bedingung wahr und Cooldown abgelaufen ist.
    // Setzt den Zeitstempel zurück, wenn die Bedingung nicht mehr gilt,
    // damit beim nächsten Auftreten sofort wieder alarmiert wird.
    auto tryAlert = [&](AlertType type, bool condition, const char* msg) {
        if (condition) {
            if (now - alertSentAt[type] >= ALERT_COOLDOWN_MS) {
                if (telegramSendMessage(msg)) {
                    alertSentAt[type] = now;
                    Serial.printf("[Telegram] Alarm gesendet: %s\n", msg);
                }
            }
        } else {
            alertSentAt[type] = 0;
        }
    };

    char buf[160];

    snprintf(buf, sizeof(buf),
             "ALARM: Sensor-Timeout - Notabschaltung aktiv!");
    tryAlert(ALERT_EMERGENCY, state.emergencyShutdown, buf);

    if (reading.valid) {
        float humLow  = c.targetHumidity - c.humidityHysteresis - ALERT_HUMIDITY_DEVIATION_PCT;
        float humHigh = c.targetHumidity + c.humidityHysteresis + ALERT_HUMIDITY_DEVIATION_PCT;

        snprintf(buf, sizeof(buf),
                 "Feuchte zu niedrig: %.1f%% (Ziel %.1f%%)",
                 reading.humidity, c.targetHumidity);
        tryAlert(ALERT_HUM_LOW, reading.humidity < humLow, buf);

        snprintf(buf, sizeof(buf),
                 "Feuchte zu hoch: %.1f%% (Ziel %.1f%%)",
                 reading.humidity, c.targetHumidity);
        tryAlert(ALERT_HUM_HIGH, reading.humidity > humHigh, buf);

        snprintf(buf, sizeof(buf),
                 "Temperatur zu niedrig: %.1f C (Ziel %.1f C)",
                 reading.temperature, c.targetTemperature);
        tryAlert(ALERT_TEMP_LOW,
                 reading.temperature < c.targetTemperature - ALERT_TEMP_DEVIATION_C, buf);

        snprintf(buf, sizeof(buf),
                 "Temperatur zu hoch: %.1f C (Ziel %.1f C)",
                 reading.temperature, c.targetTemperature);
        tryAlert(ALERT_TEMP_HIGH,
                 reading.temperature > c.targetTemperature + ALERT_TEMP_DEVIATION_C, buf);
    }
}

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
    webServer     = new WebServerHandler(cfg, store);
    webServer->begin(WIFI_SSID, WIFI_PASSWORD, WIFI_HOSTNAME);

    Serial.println("[Reifeschrank] Gestartet – Phase 5: Webserver aktiv");
    char buf[256];
    formatConfig(cfg, buf, sizeof(buf));
    Serial.println(buf);
    Serial.println("[Config] Befehle: GET | SET HUM x | SET HYST x | SET FAN_ON x | SET FAN_CYCLE x | RESET");
}

void loop() {
    serialHandler->poll();
    webServer->handle();

    controller->setTargetTemperature(cfg.targetTemperature);
    controller->setTargetHumidity(cfg.targetHumidity);
    controller->setHumidityHysteresis(cfg.humidityHysteresis);
    controller->setFanCycle(cfg.fanOnDurationMs, cfg.fanCycleMs);
    controller->setFanManualOverride(cfg.fanManualOverride);

    SensorReading   reading = sensor.read();
    ControllerState state   = controller->update(reading, millis());

    webServer->setState({reading, state, cfg});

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

    checkAlerts(reading, state, cfg);

    delay(cfg.sensorIntervalMs);
}

#endif // UNIT_TEST
