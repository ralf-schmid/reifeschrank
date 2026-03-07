#include "serial_handler.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

// ── Hilfsfunktion: führende/nachfolgende Leerzeichen entfernen ──
static const char* ltrim(const char* s) {
    while (*s && isspace((unsigned char)*s)) s++;
    return s;
}

// ── Freie Funktionen (testbar ohne Hardware) ──────────────────

ParsedCommand parseCommand(const char* raw) {
    ParsedCommand cmd;
    const char* line = ltrim(raw);

    if (strncmp(line, "GET", 3) == 0 && (line[3] == '\0' || isspace((unsigned char)line[3]))) {
        cmd.type  = CommandType::GET;
        cmd.valid = true;
        return cmd;
    }

    if (strncmp(line, "RESET", 5) == 0 && (line[5] == '\0' || isspace((unsigned char)line[5]))) {
        cmd.type  = CommandType::RESET;
        cmd.valid = true;
        return cmd;
    }

    if (strncmp(line, "SET ", 4) == 0) {
        const char* rest = ltrim(line + 4);
        char key[16]     = {0};
        float value      = 0.0f;

        // Key lesen bis Leerzeichen
        int i = 0;
        while (rest[i] && !isspace((unsigned char)rest[i]) && i < 15) {
            key[i] = rest[i];
            i++;
        }
        key[i] = '\0';

        // Wert parsen
        const char* valStr = ltrim(rest + i);
        if (*valStr == '\0') return cmd; // kein Wert → UNKNOWN/invalid
        char* end;
        value = strtof(valStr, &end);
        if (end == valStr) return cmd;  // kein gültiger Float

        if      (strcmp(key, "HUM")       == 0) cmd.type = CommandType::SET_HUM;
        else if (strcmp(key, "HYST")      == 0) cmd.type = CommandType::SET_HYST;
        else if (strcmp(key, "FAN_ON")    == 0) cmd.type = CommandType::SET_FAN_ON;
        else if (strcmp(key, "FAN_CYCLE") == 0) cmd.type = CommandType::SET_FAN_CYCLE;
        else return cmd; // unbekannter Key

        cmd.value = value;
        cmd.valid = true;
        return cmd;
    }

    return cmd; // UNKNOWN
}

bool applyCommand(const ParsedCommand& cmd, RuntimeConfig& cfg) {
    switch (cmd.type) {
        case CommandType::SET_HUM:
            if (cmd.value < 0.0f || cmd.value > 100.0f) return false;
            cfg.targetHumidity = cmd.value;
            return true;

        case CommandType::SET_HYST:
            if (cmd.value < 0.0f || cmd.value > 20.0f) return false;
            cfg.humidityHysteresis = cmd.value;
            return true;

        case CommandType::SET_FAN_ON: {
            unsigned long ms = (unsigned long)(cmd.value * 1000.0f);
            if (ms == 0 || ms > cfg.fanCycleMs) return false;
            cfg.fanOnDurationMs = ms;
            return true;
        }

        case CommandType::SET_FAN_CYCLE: {
            unsigned long ms = (unsigned long)(cmd.value * 60000.0f);
            if (ms < cfg.fanOnDurationMs) return false;
            cfg.fanCycleMs = ms;
            return true;
        }

        default:
            return false;
    }
}

void formatConfig(const RuntimeConfig& cfg, char* buf, size_t bufSize) {
    snprintf(buf, bufSize,
        "=== Aktuelle Konfiguration ===\n"
        "  Ziel-Temp.    : %.1f C\n"
        "  Ziel-Feuchte  : %.1f %%\n"
        "  Hysterese     : +/-%.1f %%\n"
        "  Luefter AN    : %lu s\n"
        "  Luefter Zyk.  : %lu min\n"
        "  Messintervall : %lu s\n"
        "==============================",
        cfg.targetTemperature,
        cfg.targetHumidity,
        cfg.humidityHysteresis,
        cfg.fanOnDurationMs  / 1000UL,
        cfg.fanCycleMs       / 60000UL,
        cfg.sensorIntervalMs / 1000UL
    );
}

// ── SerialHandler (nur auf ESP32) ─────────────────────────────

#ifndef UNIT_TEST
#include <Arduino.h>

SerialHandler::SerialHandler(RuntimeConfig& cfg, ConfigStore& store)
    : _cfg(cfg), _store(store), _pos(0)
{
    memset(_buf, 0, sizeof(_buf));
}

void SerialHandler::poll() {
    while (Serial.available()) {
        char c = (char)Serial.read();
        if (c == '\n' || c == '\r') {
            if (_pos > 0) {
                _buf[_pos] = '\0';
                _processLine();
                _pos = 0;
            }
        } else if (_pos < sizeof(_buf) - 1) {
            _buf[_pos++] = c;
        }
    }
}

void SerialHandler::_processLine() {
    ParsedCommand cmd = parseCommand(_buf);

    if (!cmd.valid && cmd.type != CommandType::GET && cmd.type != CommandType::RESET) {
        Serial.printf("[Config] Unbekannter Befehl: \"%s\"\n", _buf);
        Serial.println("[Config] Hilfe: GET | SET HUM x | SET HYST x | SET FAN_ON x | SET FAN_CYCLE x | RESET");
        return;
    }

    if (cmd.type == CommandType::GET) {
        char buf[256];
        formatConfig(_cfg, buf, sizeof(buf));
        Serial.println(buf);
        return;
    }

    if (cmd.type == CommandType::RESET) {
        _cfg = defaultConfig();
        _store.save(_cfg);
        Serial.println("[Config] Werkseinstellungen wiederhergestellt.");
        char buf[256];
        formatConfig(_cfg, buf, sizeof(buf));
        Serial.println(buf);
        return;
    }

    if (applyCommand(cmd, _cfg)) {
        _store.save(_cfg);
        Serial.println("[Config] Gespeichert.");
        char buf[256];
        formatConfig(_cfg, buf, sizeof(buf));
        Serial.println(buf);
    } else {
        Serial.println("[Config] Wert ausserhalb des gueltigen Bereichs.");
    }
}
#endif // UNIT_TEST
