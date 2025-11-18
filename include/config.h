// Pin and control configuration for Ant Weight Robot
#pragma once

// Signal pins to Budget Ant Dual Brushed ESC
// CH1 is the one-pin signal lead
// CH2 is the signal pin of the 3-pin servo lead (the other two are +5V BEC and GND)
// Choose two PWM-capable GPIOs. Avoid strapping pins (0,2,15) and pins used by Serial (1,3)
#ifndef ESC_CH1_PIN
#define ESC_CH1_PIN 25
#endif

#ifndef ESC_CH2_PIN
#define ESC_CH2_PIN 26
#endif

// Servo/ESC pulse characteristics in microseconds
#ifndef ESC_MIN_US
#define ESC_MIN_US 1000
#endif

#ifndef ESC_MAX_US
#define ESC_MAX_US 2000
#endif

#ifndef ESC_NEUTRAL_US
#define ESC_NEUTRAL_US 1500
#endif

// Output update rate for the ESCs (Hz)
#ifndef ESC_PWM_FREQ_HZ
#define ESC_PWM_FREQ_HZ 50
#endif

// Weapon ESC configuration (single brushless motor controlled by right trigger)
#ifndef WEAPON_ENABLED
#define WEAPON_ENABLED 1
#endif

#ifndef WEAPON_ESC_PIN
#define WEAPON_ESC_PIN 27
#endif

#ifndef WEAPON_ESC_MIN_US
#define WEAPON_ESC_MIN_US 1000
#endif

#ifndef WEAPON_ESC_MAX_US
#define WEAPON_ESC_MAX_US 2000
#endif

// For typical brushless (airplane) ESCs, neutral is the minimum pulse (throttle off)
#ifndef WEAPON_ESC_NEUTRAL_US
#define WEAPON_ESC_NEUTRAL_US WEAPON_ESC_MIN_US
#endif

#ifndef WEAPON_ESC_INVERT
#define WEAPON_ESC_INVERT false
#endif

#ifndef WEAPON_PWM_FREQ_HZ
#define WEAPON_PWM_FREQ_HZ 50
#endif

// Mixer and input tuning
#ifndef INPUT_DEADBAND
#define INPUT_DEADBAND 0.06f
#endif

#ifndef MAX_OUTPUT_SLEW_PER_SEC
// Limit how fast outputs can change (full-scale per second). Set 0 to disable.
#define MAX_OUTPUT_SLEW_PER_SEC 3.0f
#endif

// True to invert a channel if your wiring makes it spin the wrong way
#ifndef ESC_CH1_INVERT
#define ESC_CH1_INVERT false
#endif

#ifndef ESC_CH2_INVERT
#define ESC_CH2_INVERT true
#endif

// Bluetooth: auto-scan interval seconds between attempts when not connected
#ifndef BLE_AUTOSCAN_ENABLED
#define BLE_AUTOSCAN_ENABLED 1
#endif
