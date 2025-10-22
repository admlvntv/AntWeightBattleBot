#pragma once
#include <Arduino.h>
#include "InputSource.h"

// TODO: Implement Xbox controller input over Bluetooth.
// Suggested approaches:
//  - Bluepad32 (supports Xbox, PS, Switch controllers on ESP32): https://github.com/bluepad32/bluepad32
//  - NimBLE-Arduino with custom HID handling (more advanced)
// For now, this is a stub that returns no input.
class XboxControllerInput : public InputSource {
public:
    XboxControllerInput() = default;

    void begin() {
        // TODO: Initialize Bluetooth stack and start controller discovery/pairing
    }

    bool read(ControlCommand& out) override {
        // TODO: When controller is connected, map joysticks to out.throttle/out.steer
        // Example mapping idea (subject to tuning):
        //   throttle = -leftStickY; // forward is negative Y on many controllers
        //   steer    = rightStickX;
        //   out.enabled = controllerConnected;
        //   out.timestampMs = millis();
        (void)out; // silence unused warning
        return false; // no updates from stub
    }
};
