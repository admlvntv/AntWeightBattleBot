#include <Arduino.h>
#include "RobotConfig.h"
#include "ESCChannel.h"
#include "DifferentialDrive.h"
#include "ControlTypes.h"
#include "InputSource.h"
#include "SerialInput.h"
#include "XboxControllerInput.h"

// Select input source: set to true to use the Serial monitor for testing.
static const bool USE_SERIAL_INPUT = true;

ESCChannel escLeft;   // CH2 on ESC (Left motor)
ESCChannel escRight;  // CH1 on ESC (Right motor)
DifferentialDrive* drive = nullptr;

SerialInput serialInput;
XboxControllerInput xboxInput; // TODO: not yet active
InputSource* inputSource = nullptr;

ControlCommand lastCmd; // remembers last command for failsafe

void printHelp() {
    Serial.println();
    Serial.println("=== AntWeight BattleBot Drive ===");
    Serial.println("Pins: CH1->GPIO" + String(PIN_ESC_CH1) + ", CH2->GPIO" + String(PIN_ESC_CH2));
    Serial.println("Serial controls: w/s throttle +/- , a/d steer -/+ , space/x neutral, z zero steer, r reset");
    Serial.println("You can also send lines like: t=0.5 s=-0.2");
}

void setup() {
    Serial.begin(115200);
    delay(200);
    printHelp();

    // Attach ESC channels
    bool ok1 = escRight.attach(PIN_ESC_CH1, RC_MIN_US, RC_MAX_US, RC_NEUTRAL_US);
    bool ok2 = escLeft.attach(PIN_ESC_CH2, RC_MIN_US, RC_MAX_US, RC_NEUTRAL_US);
    if (!ok1 || !ok2) {
        Serial.println("CRITICAL ERROR: Failed to attach ESC outputs. Check pin assignments. Halting execution.");
        while (true) {} // Infinite loop to halt further execution
    }

    // Hold neutral to allow ESC to arm safely
    escLeft.neutral();
    escRight.neutral();
    Serial.println("Arming ESCs: holding neutral...");
    delay(STARTUP_NEUTRAL_MS);
    Serial.println("Arming complete.");

    static DifferentialDrive drv(escLeft, escRight);
    drive = &drv;

    if (USE_SERIAL_INPUT) {
        inputSource = &serialInput;
        Serial.println("Input: Serial monitor (see controls above)");
    } else {
        inputSource = &xboxInput;
        xboxInput.begin();
        Serial.println("Input: Xbox controller over Bluetooth (TODO stub).");
    }

    // Initialize last command as neutral
    lastCmd.throttle = 0.0f;
    lastCmd.steer = 0.0f;
    lastCmd.enabled = true;
    lastCmd.timestampMs = millis();
}

void loop() {
    ControlCommand cmd;
    bool updated = inputSource && inputSource->read(cmd);
    const unsigned long now = millis();

    if (updated) {
        lastCmd = cmd; // refresh timestamp
    }

    // Failsafe: if no updates for a while, neutral outputs
    if ((now - lastCmd.timestampMs) > FAILSAFE_TIMEOUT_MS || !lastCmd.enabled) {
        drive->neutral();
        return;
    }

    // Apply command
    drive->drive(lastCmd.throttle, lastCmd.steer);

    // Small delay to avoid busy loop
    delay(5);
}