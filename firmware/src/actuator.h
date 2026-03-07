#pragma once

#include <stdint.h>
#include <stdbool.h>

/**
 * Gemeinsames Interface für alle Aktoren (Lüfter, Befeuchter).
 * Ermöglicht Dependency Injection und testbaren Code ohne Hardware.
 */
class IActuator {
public:
    virtual ~IActuator() = default;
    virtual void setOn(bool on) = 0;
    virtual bool isOn() const = 0;
};

#ifndef UNIT_TEST
#include <Arduino.h>

/**
 * Digitaler Aktor – schaltet einen GPIO-Pin HIGH/LOW.
 * Steuert ein Relais, das den jeweiligen Stromkreis schließt bzw. öffnet.
 *   PIN 7  → Relais Lüfter     (12 V Batteriestromkreis)
 *   PIN 11 → Relais Befeuchter
 */
class DigitalActuator : public IActuator {
public:
    explicit DigitalActuator(uint8_t pin, bool activeHigh = true);
    void begin();
    void setOn(bool on) override;
    bool isOn() const override;

private:
    uint8_t _pin;
    bool    _activeHigh;
    bool    _state;
};
#endif // UNIT_TEST
