#pragma once

#include <cstdint>
#include "../include/config.h"

/**
 * Laufzeit-Konfiguration – alle änderbaren Sollwerte an einem Ort.
 * Kann über Serial oder Webinterface geändert und im NVS gespeichert werden.
 *
 * fanManualOverride: -1 = Automatik, 0 = Lüfter aus, 1 = Lüfter an
 *                   Wird NICHT im NVS persistiert (Reset nach Neustart).
 */
struct RuntimeConfig {
    float         targetTemperature;   // °C Sollwert (nur Anzeige, kein Heiz-/Kühlelement)
    float         targetHumidity;      // % rel. Luftfeuchtigkeit
    float         humidityHysteresis;  // Hysterese-Band ±
    unsigned long fanOnDurationMs;     // Lüfter-Einschaltdauer
    unsigned long fanCycleMs;          // Länge eines Lüfter-Zyklus
    unsigned long sensorIntervalMs;    // Pause zwischen Messungen
    int8_t        fanManualOverride;   // -1=auto, 0=force off, 1=force on
};

/** Compile-Time-Defaults aus config.h */
inline RuntimeConfig defaultConfig() {
    return {
        TARGET_TEMPERATURE_C,
        TARGET_HUMIDITY_PCT,
        HYSTERESIS_HUMIDITY_PCT,
        FAN_ON_DURATION_MS,
        FAN_CYCLE_MS,
        SENSOR_READ_INTERVAL_MS,
        -1  // fanManualOverride: Automatik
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
