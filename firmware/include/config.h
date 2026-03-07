#pragma once

// ── Pinbelegung ──────────────────────────────────────────────
#define PIN_FAN        7   // Lüfter – Relais (12 V Batteriestromkreis)
#define PIN_SENSOR     9   // DHT22 Temperatur & Luftfeuchtigkeit
#define PIN_HUMIDIFIER 11  // Luftbefeuchter (Relais)

// ── Sensor ───────────────────────────────────────────────────
#define DHT_TYPE       DHT22
#define SENSOR_READ_INTERVAL_MS  2000   // Mindestabstand DHT22-Lesungen

// ── Sollwerte (Defaults, überschreibbar via NVS in Phase 4) ──
#define TARGET_TEMPERATURE_C    12.0f   // °C
#define TARGET_HUMIDITY_PCT     80.0f   // %

// ── Hysterese ─────────────────────────────────────────────────
#define HYSTERESIS_TEMP_C       0.5f
#define HYSTERESIS_HUMIDITY_PCT 2.0f

// ── Sensor-Timeout ────────────────────────────────────────────
#define SENSOR_TIMEOUT_MS       10000   // nach 10s ohne gültigen Wert → Notabschaltung

// ── Lüfter-Zyklus (Luftzirkulation) ───────────────────────────
// Da kein Heiz-/Kühlelement vorhanden, läuft der Lüfter periodisch
// zur Luftverteilung, unabhängig von der Temperatur.
#define FAN_ON_DURATION_MS      30000UL   // 30s Lüfter an
#define FAN_CYCLE_MS           300000UL   // alle 5 Minuten ein Zyklus

// ── Telegram-Alarmierung ──────────────────────────────────────
// Alarm wird ausgelöst wenn Messwert außerhalb Ziel ± (Hysterese + Abweichung) liegt.
#define ALERT_HUMIDITY_DEVIATION_PCT  5.0f    // zusätzliche Toleranz über Hysterese hinaus
#define ALERT_TEMP_DEVIATION_C        2.0f    // Temperaturabweichung vom Sollwert
#define ALERT_COOLDOWN_MS        1800000UL    // min. 30 Minuten zwischen Wiederholungs-Alarmen
