#pragma once

// Pin assignments for ESC signal channels (RC PWM) on the ESP32
// You can change these to match your wiring.
// Prefer using GPIOs that are safe for PWM and not strapping pins.
static const int PIN_ESC_CH1 = 18; // Typically Right motor (CH1 on ESC)
static const int PIN_ESC_CH2 = 19; // Typically Left motor  (CH2 on ESC)

// RC pulse characteristics (microseconds)
static const int RC_MIN_US = 1000;   // Full reverse
static const int RC_MAX_US = 2000;   // Full forward
static const int RC_NEUTRAL_US = 1500; // Stop / neutral

// Safety and control settings
static const unsigned long STARTUP_NEUTRAL_MS = 1500; // Hold neutral on boot so ESC can arm
static const unsigned long FAILSAFE_TIMEOUT_MS = 500; // If no command update in this time, go neutral

// Mixer settings
static const float INPUT_DEADBAND = 0.05f;    // Ignore tiny joystick noise
static const float MAX_OUTPUT = 1.0f;         // Clamp mixed output
static const float TURN_MIX = 1.0f;           // 1.0 = full differential, <1 reduces turning strength

// Slew rate limit (units per second in normalized -1..+1 space). 0 to disable.
static const float SLEW_RATE_PER_SEC = 3.0f;  // Limits how fast command changes, helps traction
