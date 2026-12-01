// SmartQC bench test: one TMC2209 driver + 17HS8401 motor on the Rev E carrier board.
//
// Build and upload ONLY this test (it replaces whatever firmware is on the ESP32):
//   pio run -e stepper_test -t upload      then      pio device monitor
// In VS Code: pick "env:stepper_test" in the status bar, then Upload, then Serial Monitor.
//
// You drive it by typing single keys in the serial monitor (115200 baud):
//   e = enable driver (EN LOW, motor holds)     d = disable driver (EN HIGH, motor freewheels)
//   q = +1/4 turn (400 steps)   f = +1 turn (1600 steps)   F = +10 turns
//   b = -1 turn                 B = -10 turns
//   1..4 = speed 200 / 400 / 800 / 1200 steps per second (starts at 400)
//   s = slow to a stop          r = reset after an E-stop   p = print status   h = help
//
// Hardware rows checked (master doc Rev E, ESP32 pin map; skill section 2.2):
//   GPIO25 EN   -> T9 EN   -> TMC2209 EN (socket 37S). LOW = driver on. R1 10k pulls it HIGH (off) at reset.
//   GPIO26 STEP -> T9 STEP -> TMC2209 STEP. One rising edge = one 1/8 microstep (MS1, MS2 open).
//   GPIO27 DIR  -> T10 DIR -> TMC2209 DIR. Which level is "cloth forward" is not known yet;
//                 on a free shaft we only check that f and b turn opposite ways.
//   GPIO34 sense <- +24V_M through R5 100k / R6 18k, R15 100k pull-down. HIGH = motion power present.
//                 LOW = E-stop pressed, F1 blown, PSU off, or sense wire broken. All mean: stop.
//
// Safety ("fail stopped, not fail running"):
//   * The driver starts OFF. Nothing moves until you type e and then a move key.
//   * If GPIO34 reads LOW for 5 ms the test latches an E-stop: steps stop, EN goes HIGH,
//     and nothing works until motion power is back AND you type r.
//   * The loop never waits (no delay()), so the E-stop check runs every pass.
//   This is a bench test: it has no heartbeat or watchdog. The real firmware will add those.

#include <Arduino.h>           // built in: the Arduino-ESP32 core (pinMode, digitalRead, Serial, millis)
#include <FastAccelStepper.h>  // library (gin66/FastAccelStepper 2.0.1): makes the STEP pulses in hardware
#include "pins.h"              // ours: the Rev E pin numbers (PIN_EN, PIN_STEP, PIN_DIR, PIN_SENSE)

// ---------- Numbers (ours) ----------
constexpr int32_t  STEPS_PER_REV     = 200 * 8;  // 1.8 degree motor = 200 full steps, x8 for 1/8 microstep = 1600
constexpr int32_t  ACCEL_STEPS_S2    = 2000;     // acceleration in steps/s^2: gentle, reaches 1600 steps/s in 0.8 s
constexpr uint32_t ENABLE_SETTLE_MS  = 150;      // v2.5 rule: wait 150 ms after EN goes LOW before the first step
constexpr uint32_t SENSE_DEBOUNCE_MS = 5;        // GPIO34 must stay LOW this long before we call it an E-stop
constexpr uint32_t SPEEDS_HZ[] = {200, 400, 800, 1200};   // keys 1..4, in steps per second (retest guide:
                                                          //   stage 3 at 400, stage 4 at 800 and 1200)
                                                          // 1600 steps/s would be 1 motor turn per second (60 rpm)

// ---------- Objects (library types, our variable names) ----------
FastAccelStepperEngine engine;       // owns the ESP32 hardware that generates step pulses
FastAccelStepper* stepper = nullptr; // our one motor; stays nullptr if setup fails

// ---------- State (ours) ----------
bool     driverOn      = false;      // true while EN is LOW (driver powering the coils)
uint32_t enabledAtMs   = 0;          // when EN went LOW, for the 150 ms settle rule
bool     estopLatched  = false;      // true after motion power was lost, until you type r
bool     senseWasLow   = false;      // debounce helper: was GPIO34 LOW on the last pass?
uint32_t senseLowSince = 0;          // debounce helper: when GPIO34 first read LOW
uint32_t speedHz       = SPEEDS_HZ[1];  // start at 400 steps/s (a quarter turn per second)

// Is motion power present right now? (one raw read, no debounce)
bool senseHigh() { return digitalRead(PIN_SENSE) == HIGH; }

void printHelp() {
  Serial.println("Keys: e=enable d=disable  q=+1/4 turn f=+1 F=+10 b=-1 B=-10");
  Serial.println("      1..4=speed 200/400/800/1200 steps/s  s=stop  r=reset E-stop  p=status  h=help");
}

void printStatus() {
  Serial.printf("pos=%ld steps (%.2f turns)  moving=%s  speed=%lu steps/s  driver=%s  motion power=%s  estop=%s\n",
                static_cast<long>(stepper ? stepper->getCurrentPosition() : 0),
                stepper ? stepper->getCurrentPosition() / static_cast<float>(STEPS_PER_REV) : 0.0f,
                (stepper && stepper->isRunning()) ? "yes" : "no",
                static_cast<unsigned long>(speedHz),
                driverOn ? "ON (EN LOW)" : "OFF (EN HIGH)",
                senseHigh() ? "present (GPIO34 HIGH)" : "MISSING (GPIO34 LOW)",
                estopLatched ? "LATCHED" : "clear");
}

void driverOff() {
  if (stepper) stepper->disableOutputs();  // library drives EN HIGH (we told it LOW = enabled)
  digitalWrite(PIN_EN, HIGH);              // and we do it ourselves too, in case stepper is nullptr
  driverOn = false;
}

// Called once when GPIO34 has been LOW for 5 ms.
void tripEstop() {
  if (stepper) stepper->forceStop();       // empty the library's step queue at once
  driverOff();                             // EN HIGH: the coils were already dead (VM gone), now EN agrees
  estopLatched = true;
  Serial.println("ESTOP: motion power lost (E-stop pressed, F1 blown, PSU off or sense wire broken).");
  Serial.println("       Twist the E-stop out / restore 24 V, then type r.");
}

// Runs every loop pass: debounce GPIO34 and trip the E-stop.
void checkSense() {
  if (senseHigh()) { senseWasLow = false; return; }       // power present: clear the debounce timer
  if (!senseWasLow) { senseWasLow = true; senseLowSince = millis(); return; }  // first LOW: start timing
  if (!estopLatched && millis() - senseLowSince >= SENSE_DEBOUNCE_MS) tripEstop();
}

// Every move key goes through here so the safety checks live in one place.
void startMove(int32_t steps) {
  if (!stepper)       { Serial.println("NO: stepper not set up (see boot message)"); return; }
  if (estopLatched)   { Serial.println("NO: E-stop latched. Restore motion power, then type r."); return; }
  if (!driverOn)      { Serial.println("NO: driver is off. Type e first."); return; }
  if (millis() - enabledAtMs < ENABLE_SETTLE_MS) { Serial.println("NO: driver still settling, try again"); return; }
  if (stepper->isRunning()) { Serial.println("NO: already moving. Type s to stop first."); return; }
  stepper->setSpeedInHz(speedHz);          // top speed for this move
  stepper->move(steps);                    // relative move; returns at once, pulses run in the background
  Serial.printf("moving %ld steps at %lu steps/s\n", static_cast<long>(steps), static_cast<unsigned long>(speedHz));
}

void handleKey(char c) {
  switch (c) {
    case 'e':
      if (estopLatched)    { Serial.println("NO: E-stop latched. Type r first."); break; }
      if (!senseHigh())    { Serial.println("NO: no motion power (GPIO34 LOW)."); break; }
      if (!stepper)        { Serial.println("NO: stepper not set up."); break; }
      stepper->enableOutputs();            // EN LOW: coils energised, motor shaft now holds firmly
      driverOn = true; enabledAtMs = millis();
      Serial.println("driver ON: shaft should now resist turning by hand");
      break;
    case 'd':
      if (stepper && stepper->isRunning()) { Serial.println("NO: moving. Type s first."); break; }
      driverOff();
      Serial.println("driver OFF: shaft should turn freely by hand");
      break;
    case 'q': startMove(STEPS_PER_REV / 4);   break;  // 90 degrees: checks 1/8 microstep (1/16 would give 45)
    case 'f': startMove(STEPS_PER_REV);       break;
    case 'F': startMove(STEPS_PER_REV * 10);  break;
    case 'b': startMove(-STEPS_PER_REV);      break;
    case 'B': startMove(-STEPS_PER_REV * 10); break;
    case '1': case '2': case '3': case '4':
      speedHz = SPEEDS_HZ[c - '1'];        // '1' - '1' = 0 -> first entry, and so on
      Serial.printf("speed = %lu steps/s (next move)\n", static_cast<unsigned long>(speedHz));
      break;
    case 's':
      if (stepper) stepper->stopMove();    // decelerate to a stop (driver stays on and holds)
      Serial.println("stopping");
      break;
    case 'r':
      if (!estopLatched)   { Serial.println("nothing to reset"); break; }
      if (!senseHigh())    { Serial.println("NO: motion power still missing (GPIO34 LOW)."); break; }
      estopLatched = false;                // driver stays OFF: you must type e again on purpose
      Serial.println("E-stop cleared. Driver is still off: type e to enable.");
      break;
    case 'p': printStatus(); break;
    case 'h': case '?': printHelp(); break;
    case '\r': case '\n': case ' ': break; // ignore line endings the monitor may send
    default: Serial.printf("unknown key '%c' (h = help)\n", c);
  }
}

void setup() {
  // 1. Driver OFF before anything else (R1 already holds EN HIGH; now the ESP32 holds it too).
  pinMode(PIN_EN, OUTPUT);
  digitalWrite(PIN_EN, HIGH);

  // 2. GPIO34 is input only and has no internal pull resistor; R15 on the board pulls it LOW.
  pinMode(PIN_SENSE, INPUT);

  Serial.begin(115200);
  delay(200);                              // setup only: let the USB-serial link settle before printing
  Serial.println();
  Serial.println("SmartQC stepper bench test (TMC2209, 1/8 step, Rev E pins 25/26/27, sense 34)");

  // 3. Connect the library to the STEP pin, then tell it about DIR and EN.
  engine.init();
  stepper = engine.stepperConnectToPin(PIN_STEP);
  if (!stepper) {
    Serial.println("ERROR: FastAccelStepper could not use GPIO26. Motor disabled.");
  } else {
    stepper->setDirectionPin(PIN_DIR);     // default: DIR HIGH counts up (positive steps)
    stepper->setEnablePin(PIN_EN, true);   // true = LOW enables, which is how the TMC2209 works
    stepper->setAutoEnable(false);         // we switch EN ourselves with e and d
    stepper->setAcceleration(ACCEL_STEPS_S2);
    stepper->setSpeedInHz(speedHz);
    stepper->disableOutputs();             // make sure the library agrees: driver off
  }

  Serial.printf("motion power: %s\n", senseHigh() ? "present (GPIO34 HIGH)" : "MISSING (GPIO34 LOW) -> E-stop will latch");
  printHelp();
}

void loop() {
  checkSense();                            // safety first, every pass
  while (Serial.available() > 0) {         // read every key that has arrived, never wait for one
    handleKey(static_cast<char>(Serial.read()));
  }
  // Report once when a move ends (the library finishes moves in the background).
  static bool wasRunning = false;
  bool running = stepper && stepper->isRunning();
  if (wasRunning && !running) {
    Serial.printf("done: pos=%ld steps\n", static_cast<long>(stepper->getCurrentPosition()));
  }
  wasRunning = running;
}
