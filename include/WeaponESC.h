/***************************************************
 * ESP32 Differential Drive + Spinner Weapon
 * Bluetooth Control + Weapon Failsafe
 ***************************************************/

#include <BluetoothSerial.h>
BluetoothSerial BT;

//
// === USER CONFIG ===
//
const int PIN_ESC_LEFT    = 18; //this is just random numbers I can change later
const int PIN_ESC_RIGHT   = 19;
const int PIN_ESC_SPINNER = 21;

// Failsafe timeout (ms)
const unsigned long FS_TIMEOUT = 300;  // 300ms after last valid packet

// Enable drive channel failsafe too?
const bool FAILSAFE_DRIVE = false;     // Set true to neutralize drive as well

// PWM/ESC setup
const int PWM_FREQ = 50;
const int PWM_CHANNEL_LEFT  = 0;
const int PWM_CHANNEL_RIGHT = 1;
const int PWM_CHANNEL_SPIN  = 2;
const int PWM_RESOLUTION = 16;

// Pulse widths
const int PULSE_MIN = 1000;
const int PULSE_MAX = 2000;
const int PULSE_NEUTRAL = 1500;

//
// ====== HELPERS ======
//
uint32_t usToDuty(int us) {
  const int period_us = 20000;
  return (uint32_t)((((uint32_t)us) * 65535) / period_us);
}

int commandToPulse(int cmd) {
  cmd = constrain(cmd, -100, 100);
  return map(cmd, -100, 100, PULSE_MIN, PULSE_MAX);
}

void setDrive(int leftCmd, int rightCmd) {
  ledcWrite(PWM_CHANNEL_LEFT,  usToDuty(commandToPulse(leftCmd)));
  ledcWrite(PWM_CHANNEL_RIGHT, usToDuty(commandToPulse(rightCmd)));
}

void setSpinner(int spinCmd) {
  ledcWrite(PWM_CHANNEL_SPIN, usToDuty(commandToPulse(spinCmd)));
}

//
// ====== FAILSAFE ======
//
unsigned long lastPacketTime = 0;  
bool failsafeActive = false;

void checkFailsafe() {
  unsigned long now = millis();

  if (now - lastPacketTime > FS_TIMEOUT) {
    if (!failsafeActive) {
      // Trigger failsafe ONCE
      failsafeActive = true;

      // Kill weapon immediately
      setSpinner(0);

      // Optionally neutralize drive too
      if (FAILSAFE_DRIVE) {
        setDrive(0, 0);
      }

      Serial.println("** FAILSAFE TRIGGERED: No BT packets **");
      BT.println("FAILSAFE");
    }
  }
}

// If we get good control input → clear failsafe  
void clearFailsafe() {
  if (failsafeActive) {
    Serial.println("Failsafe cleared.");
    BT.println("FS_CLEAR");
  }
  failsafeActive = false;
  lastPacketTime = millis();
}

//
// ====== SETUP ======
//
void setup() {
  Serial.begin(115200);
  delay(300);

  BT.begin("CombatBot");

  ledcSetup(PWM_CHANNEL_LEFT,  PWM_FREQ, PWM_RESOLUTION);
  ledcSetup(PWM_CHANNEL_RIGHT, PWM_FREQ, PWM_RESOLUTION);
  ledcSetup(PWM_CHANNEL_SPIN,  PWM_FREQ, PWM_RESOLUTION);

  ledcAttachPin(PIN_ESC_LEFT,   PWM_CHANNEL_LEFT);
  ledcAttachPin(PIN_ESC_RIGHT,  PWM_CHANNEL_RIGHT);
  ledcAttachPin(PIN_ESC_SPINNER, PWM_CHANNEL_SPIN);

  setDrive(0, 0);
  setSpinner(0);

  Serial.println("CombatBot ready (with weapon failsafe).");
}

//
// ====== MAIN LOOP ======
//
void loop() {
  // Bluetooth incoming
  if (BT.available()) {
    String line = BT.readStringUntil('\n');

    int L, R, S;
    if (sscanf(line.c_str(), "%d %d %d", &L, &R, &S) == 3) {
      clearFailsafe();           // reset failsafe timer

      setDrive(L, R);
      setSpinner(S);

      BT.printf("ACK %d %d %d\n", L, R, S);
      Serial.printf("CMD: L:%d R:%d S:%d\n", L, R, S);
    }
  }

  // Continuously check failsafe condition
  checkFailsafe();
}
