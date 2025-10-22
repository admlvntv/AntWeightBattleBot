#pragma once
#include <Arduino.h>

struct ControlCommand {
    // Normalized throttle and steer in range [-1.0, +1.0]
    float throttle = 0.0f; // forward/back
    float steer = 0.0f;    // left/right
    bool enabled = true;   // false -> neutral output
    unsigned long timestampMs = 0; // when command was last updated
};
