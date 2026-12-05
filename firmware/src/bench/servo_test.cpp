// SmartQC bench test: MG996R servo on J1 of the Rev E carrier board.
//
// Build and upload ONLY this test (it replaces whatever firmware is on the ESP32):
//   pio run -e servo_test -t upload      then      pio device monitor
// In VS Code: pick "env:servo_test" in the status bar, then Upload, then Serial Monitor.
//
// Keys in the serial monitor (115200 baud):
//   c = centre (1500 us) and start pulses      x = stop pulses (servo goes limp)
//   + = +50 us     - = -50 us                  [ = go to MIN_US     ] = go to MAX_US
//   w = slow sweep MIN -> MAX -> centre (about 3 s)
//   r = reset after an E-stop   p = print status   h = help
//
// Hardware rows checked (master doc Rev E, ESP32 pin map and section 5.8):
//   GPIO18 -> T11 servo (20AE) -> R9 10k -> U5 buffer 1 (pin 2 in, pin 3 out, 5 V) -> R4 220R -> J1 SIG (26AE).
//             R7 10k pulls U5's input LOW whenever the ESP32 lets go of the pin: no pulses, servo idle.
//   J1: GND (24AE), +5V (25AE), SIG (26AE). Servo plug: brown, red, orange.
//   +5V_SERVO comes from U4 (XL4015 buck) on +24V_M, after the E-stop. E-stop pressed = servo has no power.
//   GPIO25 EN held HIGH (stepper driver off), STEP/DIR LOW, both lights LOW the whole time.
//
// How a hobby servo is driven: one pulse every 20 ms (50 Hz). The pulse WIDTH is the position:
//   about 1000 us = one end, 1500 us = centre, 2000 us = the other end (roughly 90 degrees apart on an MG996R).
//   The MG996R can go wider (about 500..2500 us), but past its stops it stalls and draws up to 2.5 A,
//   so this test stays inside 1000..2000 us. Widen MIN_US / MAX_US only after checking the real travel.
//
// Safety: no pulses at start (servo limp); on E-stop the pulses stop and the pin is held LOW
// (back-feed rule: U5 has lost its 5 V) until motion power is back and you type r. The loop never waits.

#include <Arduino.h>   // built in: Arduino-ESP32 core 3.x (pinMode, digitalRead, ledcAttachChannel, ledcWrite)
#include "pins.h"      // ours: Rev E pin numbers

// ---------- Numbers (ours) ----------
constexpr uint32_t SERVO_HZ    = 50;                     // one pulse every 20 ms
constexpr uint8_t  SERVO_BITS  = 16;                     // 16-bit duty: 65536 counts per 20 ms = 0.31 us per count
constexpr uint8_t  CH_SERVO    = 0;                      // LEDC channel (nothing else uses PWM in this test)
constexpr uint32_t PERIOD_US   = 1000000 / SERVO_HZ;     // 20000 us
constexpr uint16_t MIN_US      = 1000;                   // safe travel limits for this test (see header)
constexpr uint16_t MAX_US      = 2000;
constexpr uint16_t CENTRE_US   = 1500;
constexpr uint16_t STEP_US     = 50;                     // + and - keys: about 4.5 degrees
constexpr uint32_t SWEEP_MS_PER_US = 2;                  // sweep speed: 1000 us of travel in 2 s
constexpr uint32_t SWEEP_UPDATE_MS = 20;                 // update once per servo frame (the servo sees one pulse per 20 ms)
constexpr uint32_t SENSE_DEBOUNCE_MS = 5;                // GPIO34 LOW this long = E-stop

// ---------- State (ours) ----------
bool     pulsesOn      = false;        // false = pin LOW, servo limp
uint16_t widthUs       = CENTRE_US;    // pulse width to send while pulsesOn
bool     estopLatched  = false;
bool     senseWasLow   = false;
uint32_t senseLowSince = 0;

// Sweep state machine (runs inside loop(), never blocks)
enum class Sweep { Idle, ToMax, ToCentre };
Sweep    sweep         = Sweep::Idle;
uint32_t sweepLegStartMs = 0;          // when the current leg (up, or back to centre) started
uint32_t sweepLastMs   = 0;            // last servo update

// Diagnostics (the first sweep ran about 20x slower than designed; these show where the time goes)
uint32_t loopCount     = 0;            // loop passes in the current second
uint32_t loopsPerSec   = 0;            // loop passes in the last full second
uint32_t loopSecStart  = 0;
uint32_t maxWriteUs    = 0;            // longest ledcWrite() seen since boot or the last 'p'

bool senseHigh() { return digitalRead(PIN_SENSE) == HIGH; }

// Pulse width in microseconds -> LEDC duty count.
uint32_t dutyFromUs(uint16_t us) {
  return static_cast<uint32_t>((static_cast<uint64_t>(us) << SERVO_BITS) / PERIOD_US);
}

void applyServo() {
  uint32_t t0 = micros();
  ledcWrite(PIN_SERVO, pulsesOn ? dutyFromUs(widthUs) : 0);
  uint32_t took = micros() - t0;
  if (took > maxWriteUs) maxWriteUs = took;
}

void printHelp() {
  Serial.printf("Keys: c=centre+start  x=stop (limp)  +/-=%u us  [=min %u  ]=max %u  w=sweep  r=reset E-stop  p=status  h=help\n",
                STEP_US, MIN_US, MAX_US);
}

void printStatus() {
  Serial.printf("pulses=%s  width=%u us  sweep=%s  motion power=%s  estop=%s  loops/s=%lu  max write=%lu us\n",
                pulsesOn ? "ON" : "OFF (limp)", widthUs, sweep == Sweep::Idle ? "no" : "yes",
                senseHigh() ? "present (GPIO34 HIGH)" : "MISSING (GPIO34 LOW)",
                estopLatched ? "LATCHED" : "clear",
                static_cast<unsigned long>(loopsPerSec), static_cast<unsigned long>(maxWriteUs));
  maxWriteUs = 0;                        // start a fresh measurement for the next 'p'
}

void stopPulses() {
  sweep = Sweep::Idle;
  pulsesOn = false;
  applyServo();                          // duty 0 = pin held LOW
}

void tripEstop() {
  stopPulses();
  estopLatched = true;
  Serial.println("ESTOP: motion power lost (E-stop pressed, F1 blown, PSU off or sense wire broken). Pulses stopped.");
  Serial.println("       Twist the E-stop out / restore 24 V, then type r.");
}

void checkSense() {
  if (senseHigh()) { senseWasLow = false; return; }
  if (!senseWasLow) { senseWasLow = true; senseLowSince = millis(); return; }
  if (!estopLatched && millis() - senseLowSince >= SENSE_DEBOUNCE_MS) tripEstop();
}

// Every key that makes the servo move goes through here, so the checks live in one place.
bool mayMove() {
  if (estopLatched) { Serial.println("NO: E-stop latched. Restore motion power, then type r."); return false; }
  if (!senseHigh()) { Serial.println("NO: no motion power, so the servo has no 5 V."); return false; }
  return true;
}

void goTo(uint16_t us) {
  if (!mayMove()) return;
  sweep = Sweep::Idle;                   // a manual move cancels a sweep
  widthUs = constrain(us, MIN_US, MAX_US);
  pulsesOn = true;
  applyServo();
  Serial.printf("servo -> %u us\n", widthUs);
}

void startSweep() {
  if (!mayMove()) return;
  widthUs = MIN_US; pulsesOn = true; applyServo();   // jump to MIN first, then glide
  sweep = Sweep::ToMax; sweepLegStartMs = sweepLastMs = millis();
  Serial.printf("sweep: %u -> %u -> %u us\n", MIN_US, MAX_US, CENTRE_US);
}

// Called every loop pass. The position comes from the time since the leg started, so the sweep
// keeps its speed even if the loop runs slowly; the servo is updated once per 20 ms frame.
void runSweep() {
  if (sweep == Sweep::Idle) return;
  uint32_t now = millis();
  if (now - sweepLastMs < SWEEP_UPDATE_MS) return;
  sweepLastMs = now;
  uint32_t travel = (now - sweepLegStartMs) / SWEEP_MS_PER_US;   // microseconds of pulse width covered so far
  if (sweep == Sweep::ToMax) {
    widthUs = (travel >= MAX_US - MIN_US) ? MAX_US : static_cast<uint16_t>(MIN_US + travel);
    if (widthUs == MAX_US) { sweep = Sweep::ToCentre; sweepLegStartMs = now; }
  } else {
    widthUs = (travel >= MAX_US - CENTRE_US) ? CENTRE_US : static_cast<uint16_t>(MAX_US - travel);
    if (widthUs == CENTRE_US) { sweep = Sweep::Idle; Serial.println("sweep done (holding centre)"); }
  }
  applyServo();
}

void handleKey(char c) {
  switch (c) {
    case 'c': goTo(CENTRE_US); break;
    case 'x': stopPulses(); Serial.println("pulses stopped: servo limp"); break;
    case '+': goTo(widthUs + STEP_US); break;
    case '-': goTo(widthUs > STEP_US ? widthUs - STEP_US : MIN_US); break;
    case '[': goTo(MIN_US); break;
    case ']': goTo(MAX_US); break;
    case 'w': startSweep(); break;
    case 'r':
      if (!estopLatched) { Serial.println("nothing to reset"); break; }
      if (!senseHigh())  { Serial.println("NO: motion power still missing (GPIO34 LOW)."); break; }
      estopLatched = false;              // pulses stay off: you must press c (or a move key) on purpose
      Serial.println("E-stop cleared. Pulses are still off: press c.");
      break;
    case 'p': printStatus(); break;
    case 'h': case '?': printHelp(); break;
    case '\r': case '\n': case ' ': break;
    default: Serial.printf("unknown key '%c' (h = help)\n", c);
  }
}

void setup() {
  // 1. Everything that can move or light up: off, before anything else.
  pinMode(PIN_EN, OUTPUT);    digitalWrite(PIN_EN, HIGH);    // stepper driver off
  pinMode(PIN_STEP, OUTPUT);  digitalWrite(PIN_STEP, LOW);
  pinMode(PIN_DIR, OUTPUT);   digitalWrite(PIN_DIR, LOW);
  pinMode(PIN_TOP, OUTPUT);   digitalWrite(PIN_TOP, LOW);    // lights off
  pinMode(PIN_BACK, OUTPUT);  digitalWrite(PIN_BACK, LOW);
  pinMode(PIN_SERVO, OUTPUT); digitalWrite(PIN_SERVO, LOW);  // no pulses until the PWM takes over
  pinMode(PIN_SENSE, INPUT);                                 // R15 on the board pulls it LOW

  Serial.begin(115200);
  delay(200);                                                // setup only: let the USB-serial link settle
  Serial.println();
  Serial.printf("SmartQC servo bench test (GPIO18, 50 Hz, %u..%u us)\n", MIN_US, MAX_US);

  // 2. Hand the servo pin to the LEDC PWM hardware at duty 0 (no pulses).
  if (!ledcAttachChannel(PIN_SERVO, SERVO_HZ, SERVO_BITS, CH_SERVO)) {
    Serial.println("ERROR: LEDC setup failed. Servo disabled.");
    estopLatched = true;                 // refuse every move command
  }
  ledcWrite(PIN_SERVO, 0);

  Serial.printf("motion power: %s\n", senseHigh() ? "present (GPIO34 HIGH)" : "MISSING (GPIO34 LOW) -> E-stop will latch");
  printHelp();
}

void loop() {
  checkSense();                          // safety first, every pass
  while (Serial.available() > 0) handleKey(static_cast<char>(Serial.read()));
  runSweep();

  // Diagnostics: count loop passes per second.
  loopCount++;
  if (millis() - loopSecStart >= 1000) { loopsPerSec = loopCount; loopCount = 0; loopSecStart = millis(); }
}
