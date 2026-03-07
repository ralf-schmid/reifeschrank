#include "web_server.h"

// ── Freie Funktionen (nativ testbar) ─────────────────────────

void buildStatusHtml(const SystemState& s, char* buf, size_t bufSize) {
    const char* alarmBanner = s.controller.emergencyShutdown
        ? "<div class=\"alarm\">&#9888; ALARM: Sensor-Timeout &ndash; Notabschaltung aktiv!</div>"
        : "";

    const char* humColor = s.controller.humidifierOn ? "#2ecc71" : "#bdc3c7";
    const char* fanColor = s.controller.fanOn        ? "#2ecc71" : "#bdc3c7";
    const char* humText  = s.controller.humidifierOn ? "AN"  : "AUS";
    const char* fanText  = s.controller.fanOn        ? "AN"  : "AUS";

    const char* selAuto = s.config.fanManualOverride <  0 ? " selected" : "";
    const char* selOff  = s.config.fanManualOverride == 0 ? " selected" : "";
    const char* selOn   = s.config.fanManualOverride >  0 ? " selected" : "";

    char tempStr[16], humStr[16];
    if (s.sensor.valid) {
        snprintf(tempStr, sizeof(tempStr), "%.1f &deg;C", s.sensor.temperature);
        snprintf(humStr,  sizeof(humStr),  "%.1f %%",     s.sensor.humidity);
    } else {
        snprintf(tempStr, sizeof(tempStr), "--");
        snprintf(humStr,  sizeof(humStr),  "--");
    }

    size_t off = 0;

    // ── Head + Styles ──────────────────────────────────────────
    off += snprintf(buf + off, bufSize - off,
        "<!DOCTYPE html>"
        "<html lang=\"de\"><head>"
        "<meta charset=\"UTF-8\">"
        "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
        "<meta http-equiv=\"refresh\" content=\"5\">"
        "<title>Reifeschrank</title>"
        "<style>"
          "body{font-family:sans-serif;background:#1a1a2e;color:#eee;margin:0;padding:16px}"
          "h1{text-align:center;color:#e0e0e0;margin-bottom:4px}"
          ".subtitle{text-align:center;color:#888;font-size:.85em;margin-bottom:24px}"
          ".grid{display:grid;grid-template-columns:1fr 1fr;gap:12px;max-width:480px;margin:0 auto}"
          ".card{background:#16213e;border-radius:12px;padding:20px;text-align:center}"
          ".card .label{font-size:.8em;color:#888;text-transform:uppercase;letter-spacing:.1em}"
          ".card .value{font-size:2.2em;font-weight:bold;margin:8px 0}"
          ".status{border-radius:8px;padding:12px 20px;text-align:center;font-weight:bold;font-size:1.1em}"
          ".box{background:#0f3460;border-radius:12px;padding:16px;max-width:480px;margin:12px auto}"
          ".box h3{margin:0 0 10px;font-size:.9em;text-transform:uppercase;color:#888;letter-spacing:.05em}"
          ".box table{width:100%%;border-collapse:collapse;font-size:.9em}"
          ".box td{padding:4px 8px}.box td:last-child{text-align:right;color:#aaa}"
          ".fgrid{display:grid;grid-template-columns:1fr 1fr;gap:8px}"
          ".fg{display:flex;flex-direction:column;gap:3px}"
          ".fg label{font-size:.75em;color:#888;text-transform:uppercase;letter-spacing:.05em}"
          ".fg input,.fg select{"
            "background:#1a1a2e;color:#eee;border:1px solid #2a2a4e;"
            "border-radius:6px;padding:6px 8px;font-size:.9em;width:100%%;box-sizing:border-box}"
          ".fg-full{grid-column:1/-1}"
          ".btn{background:#2ecc71;color:#000;border:none;border-radius:8px;"
               "padding:10px;font-weight:bold;cursor:pointer;width:100%%;margin-top:10px;font-size:.95em}"
          ".alarm{background:#c0392b;color:#fff;border-radius:8px;padding:12px;"
                 "text-align:center;font-weight:bold;max-width:480px;margin:0 auto 12px}"
          ".footer{text-align:center;color:#555;font-size:.75em;margin-top:16px}"
        "</style></head><body>"
        "<h1>&#127829; Reifeschrank</h1>"
        "<p class=\"subtitle\">Aktualisiert alle 5 Sekunden</p>"
        "%s",
        alarmBanner
    );

    // ── Messwert-Karten ────────────────────────────────────────
    off += snprintf(buf + off, bufSize - off,
        "<div class=\"grid\">"
          "<div class=\"card\">"
            "<div class=\"label\">Temperatur</div>"
            "<div class=\"value\">%s</div>"
          "</div>"
          "<div class=\"card\">"
            "<div class=\"label\">Luftfeuchtigkeit</div>"
            "<div class=\"value\">%s</div>"
          "</div>"
          "<div class=\"status\" style=\"background:%s\">Befeuchter: %s</div>"
          "<div class=\"status\" style=\"background:%s\">L&uuml;fter: %s</div>"
        "</div>",
        tempStr, humStr,
        humColor, humText,
        fanColor, fanText
    );

    // ── Status-Tabelle ─────────────────────────────────────────
    off += snprintf(buf + off, bufSize - off,
        "<div class=\"box\">"
          "<h3>Sollwerte &amp; Konfiguration</h3>"
          "<table>"
            "<tr><td>Ziel-Temperatur</td><td>%.1f &deg;C</td></tr>"
            "<tr><td>Ziel-Feuchte</td><td>%.1f %%</td></tr>"
            "<tr><td>Hysterese</td><td>&plusmn;%.1f %%</td></tr>"
            "<tr><td>L&uuml;fter AN</td><td>%lu s</td></tr>"
            "<tr><td>L&uuml;fter Zyklus</td><td>%lu min</td></tr>"
            "<tr><td>Messintervall</td><td>%lu s</td></tr>"
          "</table>"
        "</div>",
        s.config.targetTemperature,
        s.config.targetHumidity,
        s.config.humidityHysteresis,
        s.config.fanOnDurationMs  / 1000UL,
        s.config.fanCycleMs       / 60000UL,
        s.config.sensorIntervalMs / 1000UL
    );

    // ── Einstellungsformular ───────────────────────────────────
    off += snprintf(buf + off, bufSize - off,
        "<div class=\"box\">"
          "<h3>Einstellungen</h3>"
          "<form method=\"POST\" action=\"/api/set\">"
          "<div class=\"fgrid\">"
            "<div class=\"fg\">"
              "<label>Ziel-Temperatur (&deg;C)</label>"
              "<input type=\"number\" name=\"temp\" step=\"0.5\" min=\"0\" max=\"30\" value=\"%.1f\">"
            "</div>"
            "<div class=\"fg\">"
              "<label>Ziel-Feuchte (%%)</label>"
              "<input type=\"number\" name=\"hum\" step=\"0.5\" min=\"0\" max=\"100\" value=\"%.1f\">"
            "</div>"
            "<div class=\"fg\">"
              "<label>Hysterese (&plusmn;%%)</label>"
              "<input type=\"number\" name=\"hyst\" step=\"0.1\" min=\"0.1\" max=\"10\" value=\"%.1f\">"
            "</div>"
            "<div class=\"fg\">"
              "<label>Messintervall (s)</label>"
              "<input type=\"number\" name=\"sens_int\" step=\"1\" min=\"2\" max=\"300\" value=\"%lu\">"
            "</div>"
            "<div class=\"fg\">"
              "<label>L&uuml;fter AN (s)</label>"
              "<input type=\"number\" name=\"fan_on\" step=\"1\" min=\"0\" max=\"3600\" value=\"%lu\">"
            "</div>"
            "<div class=\"fg\">"
              "<label>L&uuml;fter Zyklus (min)</label>"
              "<input type=\"number\" name=\"fan_cycle\" step=\"1\" min=\"1\" max=\"60\" value=\"%lu\">"
            "</div>"
            "<div class=\"fg fg-full\">"
              "<label>L&uuml;fter manuell</label>"
              "<select name=\"fan_override\">"
                "<option value=\"-1\"%s>Automatik (Zyklus)</option>"
                "<option value=\"0\"%s>Manuell AUS</option>"
                "<option value=\"1\"%s>Manuell AN</option>"
              "</select>"
            "</div>"
          "</div>"
          "<button class=\"btn\" type=\"submit\">&#10003;&nbsp; Speichern</button>"
          "</form>"
        "</div>",
        s.config.targetTemperature,
        s.config.targetHumidity,
        s.config.humidityHysteresis,
        s.config.sensorIntervalMs / 1000UL,
        s.config.fanOnDurationMs  / 1000UL,
        s.config.fanCycleMs       / 60000UL,
        selAuto, selOff, selOn
    );

    off += snprintf(buf + off, bufSize - off,
        "<p class=\"footer\">"
          "&#9881; Serial: GET | SET HUM x | SET HYST x | SET FAN_ON x | SET FAN_CYCLE x | RESET"
          " &nbsp;|&nbsp; <a href=\"/update\" style=\"color:#555\">OTA-Update</a>"
        "</p>"
        "</body></html>"
    );
}

void buildStatusJson(const SystemState& s, char* buf, size_t bufSize) {
    snprintf(buf, bufSize,
        "{"
          "\"sensor\":{"
            "\"valid\":%s,"
            "\"temperature\":%.2f,"
            "\"humidity\":%.2f"
          "},"
          "\"controller\":{"
            "\"fanOn\":%s,"
            "\"humidifierOn\":%s,"
            "\"emergencyShutdown\":%s"
          "},"
          "\"config\":{"
            "\"targetTemperature\":%.1f,"
            "\"targetHumidity\":%.1f,"
            "\"humidityHysteresis\":%.1f,"
            "\"fanOnDurationMs\":%lu,"
            "\"fanCycleMs\":%lu,"
            "\"sensorIntervalMs\":%lu,"
            "\"fanManualOverride\":%d"
          "}"
        "}",
        s.sensor.valid               ? "true" : "false",
        s.sensor.temperature,
        s.sensor.humidity,
        s.controller.fanOn           ? "true" : "false",
        s.controller.humidifierOn    ? "true" : "false",
        s.controller.emergencyShutdown ? "true" : "false",
        s.config.targetTemperature,
        s.config.targetHumidity,
        s.config.humidityHysteresis,
        s.config.fanOnDurationMs,
        s.config.fanCycleMs,
        s.config.sensorIntervalMs,
        (int)s.config.fanManualOverride
    );
}

void buildMetricsText(const SystemState& s, char* buf, size_t bufSize) {
    size_t off = 0;

    off += snprintf(buf + off, bufSize - off,
        "# HELP reifeschrank_temperature_celsius Gemessene Temperatur in Celsius\n"
        "# TYPE reifeschrank_temperature_celsius gauge\n"
        "reifeschrank_temperature_celsius %.2f\n"
        "# HELP reifeschrank_humidity_percent Gemessene Luftfeuchtigkeit in Prozent\n"
        "# TYPE reifeschrank_humidity_percent gauge\n"
        "reifeschrank_humidity_percent %.2f\n"
        "# HELP reifeschrank_sensor_valid Sensor liefert gueltige Werte (1=ja 0=nein)\n"
        "# TYPE reifeschrank_sensor_valid gauge\n"
        "reifeschrank_sensor_valid %d\n",
        s.sensor.valid ? s.sensor.temperature : 0.0f,
        s.sensor.valid ? s.sensor.humidity    : 0.0f,
        s.sensor.valid ? 1 : 0
    );

    off += snprintf(buf + off, bufSize - off,
        "# HELP reifeschrank_fan_on Luefter aktiv (1=an 0=aus)\n"
        "# TYPE reifeschrank_fan_on gauge\n"
        "reifeschrank_fan_on %d\n"
        "# HELP reifeschrank_humidifier_on Befeuchter aktiv (1=an 0=aus)\n"
        "# TYPE reifeschrank_humidifier_on gauge\n"
        "reifeschrank_humidifier_on %d\n"
        "# HELP reifeschrank_emergency_shutdown Notabschaltung aktiv (1=ja 0=nein)\n"
        "# TYPE reifeschrank_emergency_shutdown gauge\n"
        "reifeschrank_emergency_shutdown %d\n",
        s.controller.fanOn            ? 1 : 0,
        s.controller.humidifierOn     ? 1 : 0,
        s.controller.emergencyShutdown ? 1 : 0
    );

    off += snprintf(buf + off, bufSize - off,
        "# HELP reifeschrank_target_temperature_celsius Ziel-Temperatur in Celsius\n"
        "# TYPE reifeschrank_target_temperature_celsius gauge\n"
        "reifeschrank_target_temperature_celsius %.1f\n"
        "# HELP reifeschrank_target_humidity_percent Ziel-Luftfeuchtigkeit in Prozent\n"
        "# TYPE reifeschrank_target_humidity_percent gauge\n"
        "reifeschrank_target_humidity_percent %.1f\n"
        "# HELP reifeschrank_sensor_interval_seconds Messintervall in Sekunden\n"
        "# TYPE reifeschrank_sensor_interval_seconds gauge\n"
        "reifeschrank_sensor_interval_seconds %lu\n",
        s.config.targetTemperature,
        s.config.targetHumidity,
        s.config.sensorIntervalMs / 1000UL
    );
}

// ── WebServerHandler (nur auf ESP32) ─────────────────────────

#ifndef UNIT_TEST
#include <Arduino.h>
#include <Update.h>

WebServerHandler::WebServerHandler(RuntimeConfig& cfg, ConfigStore& store)
    : _server(80), _cfg(cfg), _store(store)
{
    _state = {{0, 0, false}, {false, false, false}, defaultConfig()};
}

void WebServerHandler::begin(const char* ssid, const char* password, const char* hostname) {
    Serial.printf("[WiFi] Verbinde mit \"%s\" ...\n", ssid);
    WiFi.setHostname(hostname);
    WiFi.begin(ssid, password);

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000UL) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[WiFi] FEHLER: Verbindung fehlgeschlagen! Webserver deaktiviert.");
        return;
    }

    Serial.printf("[WiFi] Verbunden. IP: %s\n", WiFi.localIP().toString().c_str());

    if (MDNS.begin(hostname)) {
        Serial.printf("[mDNS] Erreichbar unter http://%s.local\n", hostname);
    }

    _server.on("/",          HTTP_GET,  [this]() { _handleRoot(); });
    _server.on("/api/state", HTTP_GET,  [this]() { _handleApiState(); });
    _server.on("/api/set",   HTTP_POST, [this]() { _handleSet(); });
    _server.on("/metrics",   HTTP_GET,  [this]() { _handleMetrics(); });
    _server.on("/update",    HTTP_GET,  [this]() { _handleOtaPage(); });
    _server.on("/update",    HTTP_POST,
        [this]() {
            bool ok = !Update.hasError();
            _server.send(ok ? 200 : 500, "text/plain",
                         ok ? "Update erfolgreich – ESP32 startet neu..."
                            : "Update fehlgeschlagen – bitte erneut versuchen.");
            delay(1000);
            ESP.restart();
        },
        [this]() { _handleOtaUpload(); }
    );
    _server.onNotFound(                 [this]() { _handleNotFound(); });
    _server.begin();
    Serial.println("[Web]  HTTP-Server gestartet auf Port 80");
    Serial.println("[Web]  Routen: / | /api/state | /api/set (POST) | /metrics | /update");
}

void WebServerHandler::handle() {
    _server.handleClient();
}

void WebServerHandler::setState(const SystemState& state) {
    _state = state;
}

void WebServerHandler::_handleRoot() {
    buildStatusHtml(_state, _htmlBuf, sizeof(_htmlBuf));
    _server.send(200, "text/html; charset=utf-8", _htmlBuf);
}

void WebServerHandler::_handleApiState() {
    char buf[512];
    buildStatusJson(_state, buf, sizeof(buf));
    _server.send(200, "application/json", buf);
}

void WebServerHandler::_handleMetrics() {
    buildMetricsText(_state, _metricsBuf, sizeof(_metricsBuf));
    _server.send(200, "text/plain; version=0.0.4; charset=utf-8", _metricsBuf);
}

void WebServerHandler::_handleSet() {
    if (_server.hasArg("temp")) {
        float v = _server.arg("temp").toFloat();
        if (v >= 0.0f && v <= 30.0f) _cfg.targetTemperature = v;
    }
    if (_server.hasArg("hum")) {
        float v = _server.arg("hum").toFloat();
        if (v >= 0.0f && v <= 100.0f) _cfg.targetHumidity = v;
    }
    if (_server.hasArg("hyst")) {
        float v = _server.arg("hyst").toFloat();
        if (v >= 0.1f && v <= 20.0f) _cfg.humidityHysteresis = v;
    }
    if (_server.hasArg("sens_int")) {
        unsigned long s = (unsigned long)_server.arg("sens_int").toInt();
        if (s >= 2 && s <= 300) _cfg.sensorIntervalMs = s * 1000UL;
    }
    if (_server.hasArg("fan_on")) {
        unsigned long s = (unsigned long)_server.arg("fan_on").toInt();
        if (s > 0 && s * 1000UL <= _cfg.fanCycleMs) _cfg.fanOnDurationMs = s * 1000UL;
    }
    if (_server.hasArg("fan_cycle")) {
        unsigned long m = (unsigned long)_server.arg("fan_cycle").toInt();
        if (m >= 1 && m * 60000UL >= _cfg.fanOnDurationMs) _cfg.fanCycleMs = m * 60000UL;
    }
    if (_server.hasArg("fan_override")) {
        int v = _server.arg("fan_override").toInt();
        if (v >= -1 && v <= 1) _cfg.fanManualOverride = (int8_t)v;
    }
    _store.save(_cfg);
    _server.sendHeader("Location", "/");
    _server.send(303);
}

void WebServerHandler::_handleOtaPage() {
    _server.send(200, "text/html; charset=utf-8",
        "<!DOCTYPE html>"
        "<html lang='de'><head>"
        "<meta charset='UTF-8'>"
        "<meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<title>OTA-Update – Reifeschrank</title>"
        "<style>"
          "body{font-family:sans-serif;background:#1a1a2e;color:#eee;margin:0;padding:24px}"
          "h1{color:#e0e0e0;text-align:center}"
          ".box{background:#16213e;border-radius:12px;padding:24px;"
               "max-width:420px;margin:24px auto;text-align:center}"
          ".info{color:#888;font-size:.85em;margin-bottom:20px;line-height:1.5}"
          "input[type=file]{color:#eee;margin:12px 0;width:100%}"
          ".btn{background:#2ecc71;color:#000;border:none;border-radius:8px;"
               "padding:12px 24px;font-weight:bold;cursor:pointer;font-size:1em;margin-top:8px}"
          ".back{display:block;text-align:center;color:#888;margin-top:16px;font-size:.85em}"
          "a{color:#888}"
        "</style></head><body>"
        "<h1>&#127829; OTA-Update</h1>"
        "<div class='box'>"
          "<p class='info'>"
            "Firmware-Datei (.bin) aus PlatformIO:<br>"
            "<code>firmware/.pio/build/esp32/firmware.bin</code><br><br>"
            "Nach dem Upload startet der ESP32 automatisch neu."
          "</p>"
          "<form method='POST' action='/update' enctype='multipart/form-data'>"
            "<input type='file' name='firmware' accept='.bin' required>"
            "<br>"
            "<button class='btn' type='submit'>&#8593;&nbsp; Firmware hochladen</button>"
          "</form>"
        "</div>"
        "<a class='back' href='/'>&#8592; Zurück zur Übersicht</a>"
        "</body></html>"
    );
}

void WebServerHandler::_handleOtaUpload() {
    HTTPUpload& upload = _server.upload();

    if (upload.status == UPLOAD_FILE_START) {
        Serial.printf("[OTA] Start: %s (%u Bytes)\n", upload.filename.c_str(), upload.totalSize);
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            Serial.printf("[OTA] Fehler beim Start: %s\n", Update.errorString());
        }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            Serial.printf("[OTA] Schreibfehler: %s\n", Update.errorString());
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (Update.end(true)) {
            Serial.printf("[OTA] Abgeschlossen: %u Bytes – starte neu...\n", upload.totalSize);
        } else {
            Serial.printf("[OTA] Fehler beim Abschluss: %s\n", Update.errorString());
        }
    }
}

void WebServerHandler::_handleNotFound() {
    _server.send(404, "text/plain", "Not found");
}
#endif // UNIT_TEST
