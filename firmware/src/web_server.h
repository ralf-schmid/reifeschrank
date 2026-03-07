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

#ifndef UNIT_TEST
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>

/**
 * Startet WiFi und einen HTTP-Webserver auf Port 80.
 *
 * Routen:
 *   GET /          → HTML-Statusseite (Auto-Refresh alle 5s)
 *   GET /api/state → JSON-Status
 */
class WebServerHandler {
public:
    WebServerHandler();
    void begin(const char* ssid, const char* password, const char* hostname);
    void handle();
    void setState(const SystemState& state);

private:
    WebServer   _server;
    SystemState _state;

    void _handleRoot();
    void _handleApiState();
    void _handleNotFound();
};
#endif // UNIT_TEST
