#pragma once

#include <Arduino.h>
#include "EscChannel.h"

class DifferentialDrive {
 public:
  DifferentialDrive(EscChannel& left, EscChannel& right)
      : _left(left), _right(right) {}

  // throttle: forward/back [-1..1], steer: left/right [-1..1]
  void drive(float throttle, float steer, float deadband = 0.05f) {
    throttle = applyDeadband(throttle, deadband);
    steer = applyDeadband(steer, deadband);

    // simple mixer
    float leftOut = throttle + steer;
    float rightOut = throttle - steer;

    // normalize if any exceeds 1
    float maxMag = max(1.0f, max(fabsf(leftOut), fabsf(rightOut)));
    leftOut /= maxMag;
    rightOut /= maxMag;

    _left.setPower(leftOut);
    _right.setPower(rightOut);
  }

  void stop() {
    _left.neutral();
    _right.neutral();
  }

 private:
  static float applyDeadband(float v, float db) {
    if (fabsf(v) < db) return 0.0f;
    // re-scale outside deadband so full stick still maps to 1.0
    if (v > 0) return (v - db) / (1.0f - db);
    return (v + db) / (1.0f - db);
  }

  EscChannel& _left;
  EscChannel& _right;
};
