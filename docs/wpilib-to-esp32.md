### What you’re looking at (big picture)
This project is an ESP32/Arduino-based differential-drive robot that commands two brushed ESC channels with hobby RC-style PWM pulses. If you’ve built FRC robots with WPILib (Java), think of it as:
- `ESCChannel` ~ a very thin `MotorController` that writes servo-style pulse widths instead of percent output or velocity.
- `DifferentialDrive` ~ WPILib’s `DifferentialDrive` mixer: it takes a forward (throttle) and turn (steer) command, computes left/right values, applies deadband and slew rate, and outputs to the two ESCs.
- `SerialInput` ~ a driver-station stub. It produces `ControlCommand` updates the loop consumes, like `Joystick` updates in WPILib.
- The `loop()` is analogous to your robot `teleopPeriodic`, with a built-in failsafe that sends neutral if inputs go stale.

Key difference from many modern FRC setups: these ESCs speak hobby “RC PWM” pulses (1000–2000 microseconds at ~50 Hz), not CAN. It’s more like the old PWM Talon/Victor control mode, but on a microcontroller.

---

### PWM here means “RC servo pulses,” not duty-cycle PWM
- RC PWM is a repeating digital pulse where pulse width encodes command:
  - `RC_MIN_US` (1000 µs): full reverse
  - `RC_NEUTRAL_US` (1500 µs): stop/neutral
  - `RC_MAX_US` (2000 µs): full forward
- The ESP32 generates these pulses using the `ESP32Servo` library, which is similar to the Arduino `Servo` library but backed by ESP32’s LEDC timers. Frequency is typically 50 Hz, but the critical parameter is the pulse width in microseconds.
- ESCs “arm” by seeing neutral for a short time at boot. That’s why the code holds 1500 µs for `STARTUP_NEUTRAL_MS`.

---

### Walkthrough of the code structure

#### Pins and constants: `RobotConfig.h`
- `PIN_ESC_CH1`/`PIN_ESC_CH2`: GPIO pins for each ESC signal.
- `RC_MIN_US`/`RC_MAX_US`/`RC_NEUTRAL_US`: pulse widths mapping to full reverse/forward and neutral.
- Safety and feel:
  - `STARTUP_NEUTRAL_MS`: neutral hold to arm ESCs.
  - `FAILSAFE_TIMEOUT_MS`: if no fresh input for this long, outputs go neutral.
  - `INPUT_DEADBAND`: ignores small joystick noise.
  - `TURN_MIX`: scales turning contribution in the mixer.
  - `SLEW_RATE_PER_SEC`: rate limits changes in the command (normalized units per second) to help traction and prevent brownouts.

#### ESC abstraction: `ESCChannel.h`
- Thin wrapper around `ESP32Servo::Servo` with conveniences:
  - `attach(pin, minUs, maxUs, neutralUs)`: configures pulse range and starts at neutral.
  - `writeNormalized(value)`: takes a normalized `[-1,+1]` value and converts to µs around neutral. Positive values interpolate from neutral to max; negative interpolate to min.
  - `neutral()`: writes `neutralUs` directly.
- Mapping logic (important if you’re tuning):
  - For `v > 0`: `neutral + (max - neutral) * v`
  - For `v < 0`: `neutral + (neutral - min) * v` (note: `v` is negative)

#### Drive mixing: `DifferentialDrive.h`
- Entry point: `drive(throttle, steer)` with each in `[-1, +1]`.
- Processing steps:
  1. Apply deadband to both axes.
  2. Optional slew-rate limiting across calls using `millis()` timestamps.
  3. Mix to wheels (classic arcade drive):
     - `left = throttle + steer * TURN_MIX`
     - `right = throttle - steer * TURN_MIX`
  4. Clamp to `[-MAX_OUTPUT, +MAX_OUTPUT]` and `writeNormalized()` to each `ESCChannel`.
- `neutral()` immediately sends neutral pulses and resets the slew state.
- This is functionally similar to `new DifferentialDrive(left, right).arcadeDrive(throttle, rotation)` in WPILib, with extra rate limiting.

#### Command container: `ControlTypes.h`
- `ControlCommand` carries `throttle`, `steer`, `enabled`, and a `timestampMs` for when it last changed.

#### Input source abstraction: `InputSource.h`
- `read(ControlCommand& out)` returns true when a new command is available. Think of it like polling a `Joystick`/`XboxController` and constructing a command packet.

#### Serial testing input: `SerialInput.h`
- Lets you test without a controller. It supports:
  - Single keys: `w/s` throttle ±, `a/d` steer ±, `space`/`x` neutral, `z` zero steer, `r` reset.
  - Line commands like: `t=0.5 s=-0.2`.
- On update, it sets the `ControlCommand` values and refreshes `timestampMs`.

#### Main control loop: `src/main.cpp`
- Setup sequence:
  1. Start serial.
  2. `escRight.attach(PIN_ESC_CH1, ...)` and `escLeft.attach(PIN_ESC_CH2, ...)`.
  3. Immediately write neutral to both, print “Arming ESCs,” and `delay(STARTUP_NEUTRAL_MS)` so ESCs arm safely.
  4. Construct `DifferentialDrive` with references to both ESC channels.
  5. Choose input source (currently `SerialInput` is active while `XboxControllerInput` is a placeholder).
  6. Initialize `lastCmd` to neutral and record timestamp.
- Loop:
  1. Poll `inputSource->read(cmd)`; if it returns true, store into `lastCmd`.
  2. Failsafe: if `now - lastCmd.timestampMs > FAILSAFE_TIMEOUT_MS` or `!lastCmd.enabled`, send `neutral()` and return.
  3. Otherwise, `drive->drive(lastCmd.throttle, lastCmd.steer)` and short `delay(5)` to avoid busy wait.

---

### Mapping this to WPILib mental models
- WPILib motor controllers (SparkMAX/CANSpark) often expose closed-loop control, current limiting, and send commands over CAN. Here, there’s no bus or feedback; you’re outputting pulse widths directly to a hobby ESC expecting servo pulses.
- `DifferentialDrive` mixing is the same conceptual math as WPILib’s arcade drive. If you’ve ever done `DifferentialDrive.arcadeDrive(fwd, rot)`, this is it, with optional slew rate.
- The “robot periodic” loop here is the Arduino `loop()`. Failsafe is implemented in user code using timestamps, akin to a watchdog feeding neutral if inputs stall.
- Arming behavior is unique to hobby ESCs: they need a known neutral pulse for a short time at power-up, or they’ll refuse to drive for safety.

---

### Important practicals if you haven’t used RC PWM ESCs
- Wiring overview:
  - Each ESC channel has a 3-pin signal connector: Signal (PWM), +5V BEC (if present), and Ground. Many combat-robot brushed ESCs provide a BEC 5V; some don’t.
  - Tie grounds together: ESC ground must be common with the ESP32 ground.
  - If the ESC’s BEC provides 5V, you can often power the microcontroller from it, but validate the current capability. If you have multiple ESCs with BECs, typically only one BEC’s +5V should be connected to the logic rail to prevent back-feeding.
- Direction/inversion:
  - If one side drives backward, either swap motor leads or invert in software by negating that side’s command before `writeNormalized` (you can add an `invert` flag or multiply by `-1`). Swapping `PIN_ESC_CH1/CH2` is also an option.
- Neutral and ranges:
  - `RC_MIN_US/NEUTRAL_US/MAX_US` are typical. Some ESCs expect slightly different ranges (e.g., 1100–1900 µs). If the wheels creep at “neutral,” tweak `RC_NEUTRAL_US` slightly or run ESC calibration.
- ESC arming & calibration:
  - Many ESCs support calibration: power up at full throttle, then to full reverse, then to neutral, following beeps. If you calibrate, update the min/max/neutral constants to reflect the ESC’s learned endpoints (or just keep using 1000/1500/2000, depending on the ESC).
- Update rate and jitter:
  - Servo pulses are periodic; the library handles stable timing. Avoid blocking code that could starve the pulse generation.
- Safety:
  - The code already neutralizes on stale input (`FAILSAFE_TIMEOUT_MS`), and on boot it holds neutral (`STARTUP_NEUTRAL_MS`). Always lift the robot or remove wheels when first testing after changes.

---

### Tuning knobs you may want to adjust
- Turn feel: change `TURN_MIX`. Values < 1.0 soften rotation; > 1.0 make it more aggressive.
- Deadband: `INPUT_DEADBAND` to filter small input noise/drift.
- Output cap: `MAX_OUTPUT` to reserve headroom or soften response.
- Slew rate: `SLEW_RATE_PER_SEC` to limit acceleration/turn snaps. Set 0 to disable.
- Failsafe: `FAILSAFE_TIMEOUT_MS` to match your input update cadence.

---

### Common modifications (with where to change them)
- Invert one side:
  - Add a multiplier in `DifferentialDrive::drive` before writing:
    ```cpp
    const float leftOut = left * -1.0f;   // invert left
    const float rightOut = right * 1.0f;  // keep right
    _left.writeNormalized(leftOut);
    _right.writeNormalized(rightOut);
    ```
- Reduce turning while at high throttle (curvature-like):
  - Scale `steer` by a factor based on `abs(throttle)` before mixing, e.g. `steer *= (1.0f - 0.5f * fabsf(throttle));`.
- Add a global enable/kill switch:
  - Respect `enabled` by mapping it to a physical switch or command; `loop()` already neutralizes when `enabled == false`.

---

### If you later swap `SerialInput` for a gamepad
- `XboxControllerInput` is stubbed. You’d implement `read(ControlCommand& out)` to poll the gamepad via Bluetooth/HID and populate `throttle` and `steer`. Ensure you refresh `timestampMs` each time so the failsafe stays fed.
- Keep the same `[-1,+1]` normalized range so the mixer and ESC mapping continue to work without changes.

---

### Quick mental checklist (from WPILib to RC ESC)
- Do I have common grounds between ESC(s) and MCU? Yes.
- Do I hold neutral at boot until ESCs arm? Yes (`STARTUP_NEUTRAL_MS`).
- Are my min/neutral/max µs correct? Adjust if drift or creep.
- Is my update loop regularly refreshing commands? If not, neutralize via failsafe.
- Is inversion correct? Swap motor leads or negate one side in software.
- Are my tuning constants giving the desired feel? Adjust deadband, slew, turn mix.

---

### TL;DR mapping
- WPILib `arcadeDrive` → `DifferentialDrive::drive(throttle, steer)`
- WPILib `MotorController.set(percent)` → `ESCChannel.writeNormalized(percent)` → 1000–2000 µs pulse
- Watchdog/disable → `FAILSAFE_TIMEOUT_MS` and `enabled`
- Robot init/teleop init → neutral hold/arming in `setup()`

If you want, I can suggest exact changes for inversion, curvature drive, or swapping inputs, based on your ESC/motor behavior and controller choice.