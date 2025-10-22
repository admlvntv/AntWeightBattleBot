#pragma once
#include <Arduino.h>
#include <ESP32Servo.h>

// Simple wrapper around a Servo-like RC output channel for a brushed ESC.
// Provides normalized write in range [-1.0, +1.0] mapped to microseconds.
class ESCChannel {
public:
    ESCChannel() = default;

    // Attach the channel to a GPIO pin and configure pulse range.
    bool attach(int pin,
                int minUs,
                int maxUs,
                int neutralUs) {
        _minUs = minUs;
        _maxUs = maxUs;
        _neutralUs = neutralUs;
        _pin = pin;
        // Allocate PWM timer if needed (ESP32Servo uses these statics internally)
        bool ok = _servo.attach(pin, minUs, maxUs);
        if (ok) {
            writeMicroseconds(_neutralUs);
        }
        return ok;
    }

    // Write using normalized value [-1..+1]
    void writeNormalized(float value) {
        value = constrain(value, -1.0f, 1.0f);
        int pulse = normalizedToUs(value);
        writeMicroseconds(pulse);
    }

    // Immediate microsecond pulse write
    void writeMicroseconds(int us) {
        us = constrain(us, _minUs, _maxUs);
        _lastUs = us;
        _servo.writeMicroseconds(us);
    }

    // Convenience: set neutral pulse
    void neutral() { writeMicroseconds(_neutralUs); }

    int pin() const { return _pin; }
    int lastUs() const { return _lastUs; }

private:
    int normalizedToUs(float v) const {
        if (v > 0.0f) {
            return _neutralUs + (int)((float)(_maxUs - _neutralUs) * v);
        } else {
            return _neutralUs + (int)((float)(_neutralUs - _minUs) * v); // v is negative
        }
    }

    Servo _servo;
    int _minUs = 1000;
    int _maxUs = 2000;
    int _neutralUs = 1500;
    int _pin = -1;
    int _lastUs = 1500;
};
