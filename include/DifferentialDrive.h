#pragma once
#include <Arduino.h>
#include "ESCChannel.h"
#include "RobotConfig.h"

class DifferentialDrive {
public:
    DifferentialDrive(ESCChannel& left, ESCChannel& right)
        : _left(left), _right(right) {}

    // Apply normalized throttle/steer, each in [-1..+1]
    void drive(float throttle, float steer) {
        // Deadband
        if (fabsf(throttle) < INPUT_DEADBAND) throttle = 0.0f;
        if (fabsf(steer) < INPUT_DEADBAND) steer = 0.0f;

        // Optional slew rate limiting
        const unsigned long now = millis();
        const float dt = _lastUpdateMs ? (float)(now - _lastUpdateMs) / 1000.0f : 0.0f;
        _lastUpdateMs = now;
        if (SLEW_RATE_PER_SEC > 0.0f && dt > 0.0f) {
            const float maxDelta = SLEW_RATE_PER_SEC * dt;
            throttle = clampDelta(_prevThrottle, throttle, maxDelta);
            steer = clampDelta(_prevSteer, steer, maxDelta);
        }
        _prevThrottle = throttle;
        _prevSteer = steer;

        // Differential mix
        float left = throttle + steer * TURN_MIX;
        float right = throttle - steer * TURN_MIX;

        // Normalize to range [-1, 1]
        left = constrain(left, -MAX_OUTPUT, MAX_OUTPUT);
        right = constrain(right, -MAX_OUTPUT, MAX_OUTPUT);

        _left.writeNormalized(left);
        _right.writeNormalized(right);
    }

    void neutral() {
        _left.neutral();
        _right.neutral();
        _prevThrottle = 0.0f;
        _prevSteer = 0.0f;
        _lastUpdateMs = millis();
    }

private:
    static float clampDelta(float prev, float target, float maxDelta) {
        float delta = target - prev;
        if (delta > maxDelta) delta = maxDelta;
        if (delta < -maxDelta) delta = -maxDelta;
        return prev + delta;
    }

    ESCChannel& _left;
    ESCChannel& _right;
    float _prevThrottle = 0.0f;
    float _prevSteer = 0.0f;
    unsigned long _lastUpdateMs = 0;
};
