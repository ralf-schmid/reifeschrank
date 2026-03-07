#pragma once

#include "config_store.h"
#include <string.h>
#include <stdio.h>

/**
 * Unterstützte Serial-Befehle:
 *
 *   GET                → aktuelle Konfiguration ausgeben
 *   SET HUM <wert>     → Ziel-Luftfeuchtigkeit in % (z.B. SET HUM 82.5)
 *   SET HYST <wert>    → Hysterese-Band in %        (z.B. SET HYST 3.0)
 *   SET FAN_ON <sek>   → Lüfter-Einschaltdauer in Sekunden
 *   SET FAN_CYCLE <min>→ Lüfter-Zyklusdauer in Minuten
 *   RESET              → Werkseinstellungen wiederherstellen
 */

enum class CommandType {
    GET,
    SET_HUM,
    SET_HYST,
    SET_FAN_ON,
    SET_FAN_CYCLE,
    RESET,
    UNKNOWN
};

struct ParsedCommand {
    CommandType type  = CommandType::UNKNOWN;
    float       value = 0.0f;
    bool        valid = false;   // false wenn Parsing fehlgeschlagen
};

/**
 * Parst eine einzelne Zeile (ohne Zeilenende) in einen ParsedCommand.
 * Rein funktional, keine Hardware-Abhängigkeit → vollständig testbar.
 */
ParsedCommand parseCommand(const char* line);

/**
 * Wendet einen ParsedCommand auf eine RuntimeConfig an.
 * Gibt false zurück wenn der Wert außerhalb sinnvoller Grenzen liegt.
 */
bool applyCommand(const ParsedCommand& cmd, RuntimeConfig& cfg);

/**
 * Formatiert die aktuelle Konfiguration als menschenlesbare Zeichenkette.
 * buf muss mindestens 256 Zeichen groß sein.
 */
void formatConfig(const RuntimeConfig& cfg, char* buf, size_t bufSize);

#ifndef UNIT_TEST
#include <Arduino.h>

/**
 * Liest Zeichen von Serial, sammelt sie bis zum Zeilenende,
 * parst dann den Befehl und wendet ihn auf cfg an.
 * Persistiert Änderungen über den ConfigStore.
 *
 * Aufruf: SerialHandler::poll() einmal pro loop()-Iteration.
 */
class SerialHandler {
public:
    SerialHandler(RuntimeConfig& cfg, ConfigStore& store);
    void poll();

private:
    RuntimeConfig& _cfg;
    ConfigStore&   _store;
    char           _buf[64];
    uint8_t        _pos;

    void _processLine();
};
#endif // UNIT_TEST
