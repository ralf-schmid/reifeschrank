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

    char tempStr[16], humStr[16];
    if (s.sensor.valid) {
        snprintf(tempStr, sizeof(tempStr), "%.1f &deg;C", s.sensor.temperature);
        snprintf(humStr,  sizeof(humStr),  "%.1f %%",     s.sensor.humidity);
    } else {
        snprintf(tempStr, sizeof(tempStr), "--");
        snprintf(humStr,  sizeof(humStr),  "--");
    }

    snprintf(buf, bufSize,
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
          ".card .unit{font-size:.9em;color:#aaa}"
          ".status{border-radius:8px;padding:12px 20px;text-align:center;font-weight:bold;font-size:1.1em}"
          ".cfg{background:#0f3460;border-radius:12px;padding:16px;max-width:480px;margin:12px auto}"
          ".cfg h3{margin:0 0 10px;font-size:.9em;text-transform:uppercase;color:#888}"
          ".cfg table{width:100%%;border-collapse:collapse;font-size:.9em}"
          ".cfg td{padding:4px 8px}.cfg td:last-child{text-align:right;color:#aaa}"
          ".alarm{background:#c0392b;color:#fff;border-radius:8px;padding:12px;"
                 "text-align:center;font-weight:bold;max-width:480px;margin:0 auto 12px}"
          ".footer{text-align:center;color:#555;font-size:.75em;margin-top:16px}"
        "</style></head><body>"
        "<h1>&#127829; Reifeschrank</h1>"
        "<p class=\"subtitle\">Aktualisiert alle 5 Sekunden</p>"
        "%s"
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
        "</div>"
        "<div class=\"cfg\">"
          "<h3>Konfiguration</h3>"
          "<table>"
            "<tr><td>Ziel-Feuchte</td><td>%.1f %%</td></tr>"
            "<tr><td>Hysterese</td><td>&plusmn;%.1f %%</td></tr>"
            "<tr><td>L&uuml;fter AN</td><td>%lu s</td></tr>"
            "<tr><td>L&uuml;fter Zyklus</td><td>%lu min</td></tr>"
          "</table>"
        "</div>"
        "<p class=\"footer\">&#9881; Konfiguration per Serial: SET HUM x | SET HYST x | SET FAN_ON x | SET FAN_CYCLE x</p>"
        "</body></html>",
        alarmBanner,
        tempStr, humStr,
        humColor, humText,
        fanColor, fanText,
        s.config.targetHumidity,
        s.config.humidityHysteresis,
        s.config.fanOnDurationMs / 1000UL,
        s.config.fanCycleMs      / 60000UL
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
            "\"targetHumidity\":%.1f,"
            "\"humidityHysteresis\":%.1f,"
            "\"fanOnDurationMs\":%lu,"
            "\"fanCycleMs\":%lu"
          "}"
        "}",
        s.sensor.valid               ? "true" : "false",
        s.sensor.temperature,
        s.sensor.humidity,
        s.controller.fanOn           ? "true" : "false",
        s.controller.humidifierOn    ? "true" : "false",
        s.controller.emergencyShutdown ? "true" : "false",
        s.config.targetHumidity,
        s.config.humidityHysteresis,
        s.config.fanOnDurationMs,
        s.config.fanCycleMs
    );
}

// ── WebServerHandler (nur auf ESP32) ─────────────────────────

#ifndef UNIT_TEST
#include <Arduino.h>

WebServerHandler::WebServerHandler() : _server(80) {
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

    _server.on("/",         [this]() { _handleRoot(); });
    _server.on("/api/state",[this]() { _handleApiState(); });
    _server.onNotFound(     [this]() { _handleNotFound(); });
    _server.begin();
    Serial.println("[Web]  HTTP-Server gestartet auf Port 80");
}

void WebServerHandler::handle() {
    _server.handleClient();
}

void WebServerHandler::setState(const SystemState& state) {
    _state = state;
}

void WebServerHandler::_handleRoot() {
    char buf[4096];
    buildStatusHtml(_state, buf, sizeof(buf));
    _server.send(200, "text/html; charset=utf-8", buf);
}

void WebServerHandler::_handleApiState() {
    char buf[512];
    buildStatusJson(_state, buf, sizeof(buf));
    _server.send(200, "application/json", buf);
}

void WebServerHandler::_handleNotFound() {
    _server.send(404, "text/plain", "Not found");
}
#endif // UNIT_TEST
