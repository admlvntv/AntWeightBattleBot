#pragma once
#include <Arduino.h>
#include "InputSource.h"

// Simple interactive input using the serial monitor for testing.
// Controls:
//   w/s -> throttle +/-, a/d -> steer -/+ , space/x -> neutral, z -> zero steer, r -> reset all
// Also supports lines like: t=0.5 s=-0.2
class SerialInput : public InputSource {
public:
    explicit SerialInput(float step = 0.1f) : _step(step) {}

    bool read(ControlCommand& out) override {
        bool updated = false;
        while (Serial.available() > 0) {
            char c = (char)Serial.read();
            if (c == '\n' || c == '\r') {
                if (_line.length() > 0) {
                    updated |= parseLine(out);
                    _line = "";
                }
                continue;
            }
            if (isPrintable(c)) {
                _line += c;
            }
            // Single-key controls
            switch (c) {
                case 'w': _throttle = clamp(_throttle + _step); updated = true; break;
                case 's': _throttle = clamp(_throttle - _step); updated = true; break;
                case 'd': _steer = clamp(_steer + _step); updated = true; break;
                case 'a': _steer = clamp(_steer - _step); updated = true; break;
                case 'x': case ' ': _throttle = 0.0f; _steer = 0.0f; updated = true; break;
                case 'z': _steer = 0.0f; updated = true; break;
                case 'r': _throttle = 0.0f; _steer = 0.0f; updated = true; break;
                default: break;
            }
        }
        if (updated) {
            out.throttle = _throttle;
            out.steer = _steer;
            out.enabled = true;
            out.timestampMs = millis();
        }
        return updated;
    }

private:
    static float clamp(float v) { return v < -1.0f ? -1.0f : (v > 1.0f ? 1.0f : v); }

    bool parseLine(ControlCommand& out) {
        // crude parser: look for t=<num> and s=<num>
        float t = _throttle;
        float s = _steer;
        char buf[64];
        _line.toCharArray(buf, sizeof(buf));
        char* p = buf;
        bool any = false;
        while (*p) {
            // skip spaces
            while (*p == ' ') p++;
            if (*p == 't' && *(p+1) == '=') {
                p += 2; t = atof(p); any = true; }
            if (*p == 's' && *(p+1) == '=') {
                p += 2; s = atof(p); any = true; }
            p++;
        }
        if (any) {
            _throttle = clamp(t);
            _steer = clamp(s);
            out.throttle = _throttle;
            out.steer = _steer;
            out.enabled = true;
            out.timestampMs = millis();
            return true;
        }
        return false;
    }

    float _step;
    float _throttle = 0.0f;
    float _steer = 0.0f;
    String _line;
};
