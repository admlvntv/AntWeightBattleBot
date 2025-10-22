#pragma once
#include <Arduino.h>
#include "ControlTypes.h"

// Abstract input provider. Examples: Bluetooth gamepad, RC receiver, Serial test input
class InputSource {
public:
    virtual ~InputSource() = default;

    // Returns true if a new command was produced this call
    virtual bool read(ControlCommand& out) = 0;
};
