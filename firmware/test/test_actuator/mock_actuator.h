#pragma once

#include "../../src/actuator.h"

/**
 * Mock-Aktor für Unit-Tests.
 * Protokolliert alle setOn()-Aufrufe, ohne echte Hardware anzusteuern.
 */
class MockActuator : public IActuator {
public:
    bool _state = false;
    int  callCount = 0;

    void setOn(bool on) override {
        _state = on;
        callCount++;
    }

    bool isOn() const override {
        return _state;
    }

    void reset() {
        _state = false;
        callCount = 0;
    }
};
