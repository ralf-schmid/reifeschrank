#pragma once

#include "sensor.h"
#include "actuator.h"

/**
 * Zustand des Reglers – für Logging und Tests auswertbar.
 */
struct ControllerState {
    bool fanOn;
    bool humidifierOn;
    bool emergencyShutdown;   // true wenn Sensor-Timeout ausgelöst
};

/**
 * Regler-Interface – ermöglicht Dependency Injection im Test.
 */
class IController {
public:
    virtual ~IController() = default;
    virtual ControllerState update(const SensorReading& reading, unsigned long nowMs) = 0;
    virtual ControllerState getState() const = 0;
};

/**
 * Hysterese-Regler für Luftfeuchtigkeit und periodische Lüfterzirkulation.
 *
 * Luftfeuchtigkeit:
 *   - Befeuchter AN  wenn Feuchte < (Ziel - Hysterese)
 *   - Befeuchter AUS wenn Feuchte > (Ziel + Hysterese)
 *   - im Band: aktuellen Zustand halten
 *
 * Lüfter (Luftzirkulation, kein Temperaturregler):
 *   - läuft FAN_ON_DURATION_MS lang, danach Pause bis FAN_CYCLE_MS abgelaufen
 *
 * Notabschaltung:
 *   - Sensor liefert länger als SENSOR_TIMEOUT_MS keinen gültigen Wert
 *   → beide Aktoren werden abgeschaltet bis wieder gültige Werte kommen
 */
class HysteresisController : public IController {
public:
    HysteresisController(IActuator& fan,
                         IActuator& humidifier,
                         float targetHumidity,
                         float humidityHysteresis,
                         unsigned long fanOnDurationMs,
                         unsigned long fanCycleMs,
                         unsigned long sensorTimeoutMs);

    ControllerState update(const SensorReading& reading, unsigned long nowMs) override;
    ControllerState getState() const override;

    // Laufzeit-Konfiguration aktualisierbar (Phase 4: Serial-Konfiguration)
    void setTargetHumidity(float v)                              { _targetHumidity     = v; }
    void setHumidityHysteresis(float v)                         { _humidityHysteresis = v; }
    void setFanCycle(unsigned long onMs, unsigned long cycleMs)  { _fanOnDurationMs = onMs; _fanCycleMs = cycleMs; }

private:
    IActuator&    _fan;
    IActuator&    _humidifier;

    float         _targetHumidity;
    float         _humidityHysteresis;
    unsigned long _fanOnDurationMs;
    unsigned long _fanCycleMs;
    unsigned long _sensorTimeoutMs;

    unsigned long _lastValidReadingMs;
    unsigned long _fanCycleStartMs;
    bool          _emergencyShutdown;
    bool          _initialized;

    void _applyEmergencyShutdown();
    void _updateFan(unsigned long nowMs);
    void _updateHumidifier(float humidity);
};
