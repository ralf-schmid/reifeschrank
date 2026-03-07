#pragma once

#include "../include/config.h"

/**
 * Laufzeit-Konfiguration – alle änderbaren Sollwerte an einem Ort.
 * Kann über Serial geändert und im NVS des ESP32 gespeichert werden.
 */
struct RuntimeConfig {
    float         targetHumidity;      // % rel. Luftfeuchtigkeit
    float         humidityHysteresis;  // Hysterese-Band ±
    unsigned long fanOnDurationMs;     // Lüfter-Einschaltdauer
    unsigned long fanCycleMs;          // Länge eines Lüfter-Zyklus
};

/** Compile-Time-Defaults aus config.h */
inline RuntimeConfig defaultConfig() {
    return {
        TARGET_HUMIDITY_PCT,
        HYSTERESIS_HUMIDITY_PCT,
        FAN_ON_DURATION_MS,
        FAN_CYCLE_MS
    };
}

#ifndef UNIT_TEST
#include <Preferences.h>

/**
 * Liest und schreibt die RuntimeConfig in den NVS (Non-Volatile Storage)
 * des ESP32 über die Arduino-Preferences-Bibliothek.
 *
 * Namespace "rschrank", Keys:
 *   hum      → targetHumidity
 *   hyst     → humidityHysteresis
 *   fan_on   → fanOnDurationMs
 *   fan_cyc  → fanCycleMs
 */
class ConfigStore {
public:
    void          begin();
    RuntimeConfig load();
    void          save(const RuntimeConfig& cfg);
    void          reset();

private:
    Preferences _prefs;
};
#endif // UNIT_TEST
