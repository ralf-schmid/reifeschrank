#include "controller.h"

HysteresisController::HysteresisController(IActuator& fan,
                                            IActuator& humidifier,
                                            float targetHumidity,
                                            float humidityHysteresis,
                                            unsigned long fanOnDurationMs,
                                            unsigned long fanCycleMs,
                                            unsigned long sensorTimeoutMs)
    : _fan(fan)
    , _humidifier(humidifier)
    , _targetTemperature(0.0f)
    , _targetHumidity(targetHumidity)
    , _humidityHysteresis(humidityHysteresis)
    , _fanOnDurationMs(fanOnDurationMs)
    , _fanCycleMs(fanCycleMs)
    , _sensorTimeoutMs(sensorTimeoutMs)
    , _fanManualOverride(-1)
    , _lastValidReadingMs(0)
    , _fanCycleStartMs(0)
    , _emergencyShutdown(false)
    , _initialized(false)
{}

ControllerState HysteresisController::update(const SensorReading& reading, unsigned long nowMs) {
    // Beim ersten Aufruf: Zeitbasis setzen
    if (!_initialized) {
        _fanCycleStartMs      = nowMs;
        _lastValidReadingMs   = nowMs;
        _initialized          = true;
    }

    if (reading.valid) {
        _lastValidReadingMs = nowMs;
        _emergencyShutdown  = false;
        _updateHumidifier(reading.humidity);
        _updateFan(nowMs);
    } else {
        unsigned long silentMs = nowMs - _lastValidReadingMs;
        if (silentMs >= _sensorTimeoutMs) {
            _emergencyShutdown = true;
            _applyEmergencyShutdown();
        }
        // innerhalb des Timeouts: Aktoren unverändert lassen
    }

    return getState();
}

ControllerState HysteresisController::getState() const {
    return {_fan.isOn(), _humidifier.isOn(), _emergencyShutdown};
}

// ── Private Methoden ──────────────────────────────────────────

void HysteresisController::_applyEmergencyShutdown() {
    _fan.setOn(false);
    _humidifier.setOn(false);
}

void HysteresisController::_updateFan(unsigned long nowMs) {
    if (_fanManualOverride >= 0) {
        _fan.setOn(_fanManualOverride == 1);
        return;
    }

    unsigned long elapsed = nowMs - _fanCycleStartMs;

    if (elapsed >= _fanCycleMs) {
        // neuen Zyklus starten
        _fanCycleStartMs = nowMs;
        elapsed = 0;
    }

    _fan.setOn(elapsed < _fanOnDurationMs);
}

void HysteresisController::_updateHumidifier(float humidity) {
    float lower = _targetHumidity - _humidityHysteresis;
    float upper = _targetHumidity + _humidityHysteresis;

    if (humidity < lower) {
        _humidifier.setOn(true);
    } else if (humidity > upper) {
        _humidifier.setOn(false);
    }
    // im Hysterese-Band: Zustand halten
}
