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

    // Laufzeit-Konfiguration aktualisierbar
    void setTargetTemperature(float v)                           { _targetTemperature  = v; }
    void setTargetHumidity(float v)                              { _targetHumidity     = v; }
    void setHumidityHysteresis(float v)                         { _humidityHysteresis = v; }
    void setFanCycle(unsigned long onMs, unsigned long cycleMs)  { _fanOnDurationMs = onMs; _fanCycleMs = cycleMs; }
    // -1 = Automatik, 0 = Lüfter aus, 1 = Lüfter an
    void setFanManualOverride(int8_t v)                          { _fanManualOverride  = v; }

private:
    IActuator&    _fan;
    IActuator&    _humidifier;

    float         _targetTemperature;
    float         _targetHumidity;
    float         _humidityHysteresis;
    unsigned long _fanOnDurationMs;
    unsigned long _fanCycleMs;
    unsigned long _sensorTimeoutMs;
    int8_t        _fanManualOverride;  // -1=auto, 0=force off, 1=force on

    unsigned long _lastValidReadingMs;
    unsigned long _fanCycleStartMs;
    bool          _emergencyShutdown;
    bool          _initialized;

    void _applyEmergencyShutdown();
    void _updateFan(unsigned long nowMs);
    void _updateHumidifier(float humidity);
};
