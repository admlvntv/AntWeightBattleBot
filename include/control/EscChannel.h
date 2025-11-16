#pragma once

#include <Arduino.h>
#include <ESP32Servo.h>

class EscChannel {
 public:
  EscChannel()
      : _attached(false), _minUs(1000), _maxUs(2000), _neutralUs(1500), _invert(false),
        _currentCmd(0.0f), _lastUpdateMillis(0), _slewPerSec(0.0f) {}

  void attach(int gpioPin, int minUs, int maxUs, int neutralUs, bool invert, int pwmFreqHz = 50) {
    _minUs = minUs;
    _maxUs = maxUs;
    _neutralUs = neutralUs;
    _invert = invert;
    _servo.setPeriodHertz(pwmFreqHz);
    _servo.attach(gpioPin, _minUs, _maxUs);
    _attached = true;
    writeMicroseconds(_neutralUs);
  }

  void setSlewLimitPerSec(float maxDeltaPerSec) { _slewPerSec = maxDeltaPerSec; }

  // power in [-1.0, 1.0]
  void setPower(float power) {
    if (!_attached) return;
    power = constrain(power, -1.0f, 1.0f);
    if (_invert) power = -power;

    // Apply slew-rate limiting if configured
    if (_slewPerSec > 0.0f) {
      uint32_t now = millis();
      float dt = (now - _lastUpdateMillis) / 1000.0f;
      _lastUpdateMillis = now;
      float maxStep = _slewPerSec * dt;
      float delta = power - _currentCmd;
      delta = constrain(delta, -maxStep, maxStep);
      _currentCmd += delta;
    } else {
      _currentCmd = power;
    }

    int us = cmdToUs(_currentCmd);
    writeMicroseconds(us);
  }

  void neutral() { setPower(0.0f); }

  // Direct write for initialization/calibration
  void writeMicroseconds(int us) { if (_attached) _servo.writeMicroseconds(us); }

  int cmdToUs(float cmd) const {
    // Map -1..1 around neutral to min/max
    if (cmd >= 0.0f) {
      return _neutralUs + (int)roundf(cmd * (float)(_maxUs - _neutralUs));
    } else {
      return _neutralUs + (int)roundf(cmd * (float)(_neutralUs - _minUs));
    }
  }

 private:
  Servo _servo;
  bool _attached;
  int _minUs, _maxUs, _neutralUs;
  bool _invert;
  float _currentCmd;
  uint32_t _lastUpdateMillis;
  float _slewPerSec;
};
