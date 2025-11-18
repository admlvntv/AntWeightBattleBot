// Ant Weight Robot - Differential Drive with Xbox Controller over BLE
#include <Arduino.h>
#include <BLEGamepadClient.h>
#include <xbox/XboxController.h>

#include "config.h"
#include "control/EscChannel.h"
#include "control/DifferentialDrive.h"

// ESC channels: treat CH1 as left, CH2 as right by convention
static EscChannel escLeft;
static EscChannel escRight;
static DifferentialDrive drive(escLeft, escRight);

#if WEAPON_ENABLED
static EscChannel escWeapon; // Single brushless weapon ESC
#endif

// Gamepad controller instance
static XboxController controller;

// Shared state updated from BLE callback
static volatile float s_throttle = 0.0f; // forward/back using Left Stick Y
static volatile float s_steer = 0.0f;    // left/right using Left Stick X
#if WEAPON_ENABLED
static volatile float s_weapon = 0.0f;   // weapon throttle using Right Trigger (0..1)
#endif
static volatile uint32_t s_lastInputMs = 0;

// Configuration
static constexpr uint32_t ARM_TIME_MS = 2000;   // hold neutral to arm ESCs
static constexpr uint32_t FAILSAFE_MS = 400;    // stop if no input for this long

static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// Called whenever the controller sends new controls
static void onControlsUpdate(XboxControlsEvent& e) {
  // Library defines +Y as up; treat up as forward. Adjust here if needed.
  s_throttle = clampf(e.leftStickY, -1.0f, 1.0f);
  s_steer = clampf(e.rightStickX, -1.0f, 1.0f);
#if WEAPON_ENABLED
  s_weapon = clampf(e.rightTrigger, 0.0f, 1.0f);
#endif
  s_lastInputMs = millis();
}

static void onControllerConnect(XboxController& ctrl) {
  Serial.printf("Controller connected: %s\n", ctrl.getAddress().toString().c_str());
}

static void onControllerDisconnect(XboxController& ctrl) {
  Serial.printf("Controller disconnected: %s\n", ctrl.getLastAddress().toString().c_str());
  // Immediately stop for safety
  s_throttle = 0.0f;
  s_steer = 0.0f;
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("AntWeightBattleBot starting up...");

  // Initialize ESC outputs
  escLeft.attach(ESC_CH1_PIN, ESC_MIN_US, ESC_MAX_US, ESC_NEUTRAL_US, ESC_CH1_INVERT, ESC_PWM_FREQ_HZ);
  escRight.attach(ESC_CH2_PIN, ESC_MIN_US, ESC_MAX_US, ESC_NEUTRAL_US, ESC_CH2_INVERT, ESC_PWM_FREQ_HZ);
  escLeft.setSlewLimitPerSec(MAX_OUTPUT_SLEW_PER_SEC);
  escRight.setSlewLimitPerSec(MAX_OUTPUT_SLEW_PER_SEC);

#if WEAPON_ENABLED
  // Initialize weapon ESC (neutral at min pulse for one-direction brushless ESCs)
  escWeapon.attach(WEAPON_ESC_PIN, WEAPON_ESC_MIN_US, WEAPON_ESC_MAX_US, WEAPON_ESC_NEUTRAL_US,
                   WEAPON_ESC_INVERT, WEAPON_PWM_FREQ_HZ);
  escWeapon.setSlewLimitPerSec(MAX_OUTPUT_SLEW_PER_SEC);
#endif

  // Arm ESCs by holding neutral for a short period
  escLeft.neutral();
  escRight.neutral();
#if WEAPON_ENABLED
  escWeapon.neutral();
#endif
  Serial.println("Arming ESCs (neutral)...");
  delay(ARM_TIME_MS);

  // Initialize BLE gamepad client and controller
  controller.begin();
  controller.onConnect(onControllerConnect);
  controller.onDisconnect(onControllerDisconnect);
  controller.onUpdate(onControlsUpdate);

  // Optionally enable verbose logging during development
  // BLEGamepadClient::enableDebugLog();

  Serial.println("Setup complete. Waiting for controller...");
}

void loop() {
  // Failsafe: if no input recently or controller not connected, stop motors
  const uint32_t now = millis();
  const bool connected = controller.isConnected();
  if (!connected || (now - s_lastInputMs) > FAILSAFE_MS) {
    drive.stop();
#if WEAPON_ENABLED
    escWeapon.neutral();
#endif
    delay(10);
    return;
  }

  // Snapshot volatile inputs
  float throttle = s_throttle;
  float steer = s_steer;

  // Mix and drive. Deadband configured in config.h
  drive.drive(throttle, steer, INPUT_DEADBAND);

#if WEAPON_ENABLED
  // Apply weapon throttle: map 0..1 directly (EscChannel supports neutral==min)
  escWeapon.setPower(s_weapon);
#endif

  // Run at ~100 Hz loop
  delay(10);
}