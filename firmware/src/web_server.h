#pragma once

#include "sensor.h"
#include "controller.h"
#include "config_store.h"
#include <stddef.h>
#include <string.h>
#include <stdio.h>

/**
 * Aktueller Gesamtzustand – wird vom Webserver gerendert.
 * Wird in main.cpp nach jedem loop()-Durchlauf befüllt.
 */
struct SystemState {
    SensorReading   sensor;
    ControllerState controller;
    RuntimeConfig   config;
};

/**
 * Baut die HTML-Statusseite als nullterminierte Zeichenkette.
 * Rein funktional, keine Hardware-Abhängigkeit → nativ testbar.
 * buf sollte mindestens 4096 Byte groß sein.
 */
void buildStatusHtml(const SystemState& state, char* buf, size_t bufSize);

/**
 * Baut die JSON-API-Antwort (/api/state).
 * buf sollte mindestens 256 Byte groß sein.
 */
void buildStatusJson(const SystemState& state, char* buf, size_t bufSize);

/**
 * Baut eine Prometheus-kompatible Metriken-Seite (/metrics).
 * Für Grafana-Anbindung via Prometheus-Scrape.
 * buf sollte mindestens 2048 Byte groß sein.
 */
void buildMetricsText(const SystemState& state, char* buf, size_t bufSize);

#ifndef UNIT_TEST
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>

/**
 * Startet WiFi und einen HTTP-Webserver auf Port 80.
 *
 * Routen:
 *   GET  /          → HTML-Statusseite mit Einstellungsformular (Auto-Refresh alle 5s)
 *   GET  /api/state → JSON-Status
 *   GET  /metrics   → Prometheus-Metriken für Grafana
 *   POST /api/set   → Konfiguration ändern (Formular-Submit)
 */
class WebServerHandler {
public:
    WebServerHandler(RuntimeConfig& cfg, ConfigStore& store);
    void begin(const char* ssid, const char* password, const char* hostname);
    void handle();
    void setState(const SystemState& state);

private:
    WebServer      _server;
    SystemState    _state;
    RuntimeConfig& _cfg;
    ConfigStore&   _store;
    char           _htmlBuf[8192];
    char           _metricsBuf[2048];

    void _handleRoot();
    void _handleApiState();
    void _handleMetrics();
    void _handleSet();
    void _handleOtaPage();
    void _handleOtaUpload();
    void _handleNotFound();
};
#endif // UNIT_TEST
