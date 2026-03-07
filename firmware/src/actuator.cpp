#include "actuator.h"

#ifndef UNIT_TEST

DigitalActuator::DigitalActuator(uint8_t pin, bool activeHigh)
    : _pin(pin), _activeHigh(activeHigh), _state(false) {}

void DigitalActuator::begin() {
    pinMode(_pin, OUTPUT);
    setOn(false); // sicherer Ausgangszustand: alles aus
}

void DigitalActuator::setOn(bool on) {
    _state = on;
    digitalWrite(_pin, (_activeHigh ? on : !on) ? HIGH : LOW);
}

bool DigitalActuator::isOn() const {
    return _state;
}

#endif // UNIT_TEST
