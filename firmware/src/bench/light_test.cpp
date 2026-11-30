// SmartQC bench test: top and back LED strips on the Rev E carrier board.
//
// Build and upload ONLY this test (it replaces whatever firmware is on the ESP32):
//   pio run -e light_test -t upload      then      pio device monitor
// In VS Code: pick "env:light_test" in the status bar, then Upload, then Serial Monitor.
//
// Keys in the serial monitor (115200 baud):
//   t = top light on (back off)     b = back light on (top off)     o = both off
//   1..9 = brightness 10%..90%      f = full brightness (100%)      (applies to the light that is on)
//   r = reset after an E-stop       p = print status                h = help
//   s = sense scan: 1 s of GPIO34 readings (how often and how long it reads LOW) plus its voltage range
//
// Hardware rows checked (master doc Rev E, ESP32 pin map; skill section 2.2):
//   GPIO23 TOP  -> T10 TOP  -> R10 10k -> U5 buffer 3 (pin 9 in, pin 8 out, 5 V) -> R2 220R -> Q1 IRLZ34N gate.
//                 HIGH = on. R8 10k pulls U5's input low (light off) whenever the ESP32 lets go of the pin.
//   GPIO19 BACK -> T13 BACK -> R11 10k -> U5 buffer 4 (pin 12 in, pin 11 out) -> R13 220R -> Q2 IRLZ34N gate.
//                 HIGH = on. R12, R14 and R16 (Rev E) pull it off.
//   GPIO34 sense: HIGH = motion power present. U5 gets its 5 V from U4, which runs on +24V_M (after the E-stop),
//                 so with the E-stop pressed the lights CANNOT turn on. That is by design.
//   GPIO25 EN is held HIGH (stepper driver off), STEP/DIR LOW, GPIO18 servo LOW (no pulses) the whole time.
//
// PWM ("pulse width modulation"): the pin switches fully on and off 25,000 times a second.
// The fraction of time it is on (the "duty") sets the brightness. 11 bits = duty 0..2047.
// A multimeter can't follow 25 kHz, so it shows the AVERAGE: 50% duty reads about half the full voltage.
//
// Safety: both lights start off; only one light is ever on (v2.5 rule: each light has one job, and it keeps
// the strips under the 2.4 A cap at 12 V); on E-stop every PWM output goes to 0 (back-feed rule, master doc)
// and stays off until motion power is back and you type r. The loop never waits.

#include <Arduino.h>   // built in: Arduino-ESP32 core 3.x (pinMode, digitalRead, ledcAttachChannel, ledcWrite)
#include "pins.h"      // ours: Rev E pin numbers

// ---------- Numbers (ours) ----------
constexpr uint32_t LIGHT_HZ   = 25000;                  // master doc "Values to set": 25 kHz
constexpr uint8_t  LIGHT_BITS = 11;                     // 11-bit resolution
constexpr uint32_t DUTY_MAX   = (1u << LIGHT_BITS) - 1; // 2047 = full on
constexpr uint8_t  CH_TOP     = 0;                      // LEDC channels 0 and 1 share one timer,
constexpr uint8_t  CH_BACK    = 1;                      //   so they must use the same frequency and bits (they do)
constexpr uint32_t SENSE_DEBOUNCE_MS = 5;               // GPIO34 LOW this long = E-stop

// ---------- State (ours) ----------
enum class Light { Off, Top, Back };   // which light is on; never both
Light    lightOn       = Light::Off;
uint8_t  percent       = 20;           // start dim: first light-up draws little current
bool     estopLatched  = false;
bool     senseWasLow   = false;
uint32_t senseLowSince = 0;

bool senseHigh() { return digitalRead(PIN_SENSE) == HIGH; }
uint32_t dutyFromPercent(uint8_t pc) { return static_cast<uint32_t>(pc) * DUTY_MAX / 100; }

const char* lightName() {
  switch (lightOn) { case Light::Top: return "TOP"; case Light::Back: return "BACK"; default: return "OFF"; }
}

// Write the PWM duty to both pins from the current state. The light that is not chosen always gets 0.
void applyLights() {
  uint32_t d = dutyFromPercent(percent);
  ledcWrite(PIN_TOP,  lightOn == Light::Top  ? d : 0);
  ledcWrite(PIN_BACK, lightOn == Light::Back ? d : 0);
}

void printHelp() {
  Serial.println("Keys: t=top on  b=back on  o=off  1..9=10..90%  f=100%  r=reset E-stop  p=status  s=sense scan  h=help");
}

void printStatus() {
  uint32_t d = dutyFromPercent(percent);
  Serial.printf("light=%s  brightness=%u%% (duty %lu of %lu)  motion power=%s  estop=%s\n",
                lightName(), percent, static_cast<unsigned long>(d), static_cast<unsigned long>(DUTY_MAX),
                senseHigh() ? "present (GPIO34 HIGH)" : "MISSING (GPIO34 LOW)",
                estopLatched ? "LATCHED" : "clear");
}

void tripEstop() {
  lightOn = Light::Off;
  ledcWrite(PIN_TOP, 0);                 // back-feed rule: U5 has lost its 5 V, so drive its inputs LOW
  ledcWrite(PIN_BACK, 0);
  digitalWrite(PIN_SERVO, LOW);
  estopLatched = true;
  Serial.println("ESTOP: motion power lost (E-stop pressed, F1 blown, PSU off or sense wire broken). Lights off.");
  Serial.println("       Twist the E-stop out / restore 24 V, then type r.");
}

void checkSense() {
  if (senseHigh()) { senseWasLow = false; return; }
  if (!senseWasLow) { senseWasLow = true; senseLowSince = millis(); return; }
  if (!estopLatched && millis() - senseLowSince >= SENSE_DEBOUNCE_MS) tripEstop();
}

// Diagnostic (key s): measure how GPIO34 behaves over time, at the ESP32's own pin.
// Blocks the loop for about 1.2 s; the lights stay as they are meanwhile (an E-stop still cuts them in hardware).
void senseScan() {
  // 1. Digital: read the pin every 20 us for 1 s = 50,000 readings.
  const uint32_t N = 50000, STEP_US = 20;
  uint32_t lows = 0, changes = 0, run = 0, longestRun = 0;
  int prev = digitalRead(PIN_SENSE);
  uint32_t t0 = micros();
  for (uint32_t i = 0; i < N; i++) {
    while (micros() - t0 < i * STEP_US) { }        // wait for the next 20 us slot
    int v = digitalRead(PIN_SENSE);
    if (v == LOW) { lows++; run++; if (run > longestRun) longestRun = run; } else { run = 0; }
    if (v != prev) { changes++; prev = v; }
  }
  // 2. Analog: 1000 voltage readings, one every 100 us (0.1 s covers several 50/100 Hz cycles).
  uint32_t vmin = 99999, vmax = 0, vsum = 0;
  t0 = micros();
  for (uint32_t i = 0; i < 1000; i++) {
    while (micros() - t0 < i * 100) { }
    uint32_t mv = analogReadMilliVolts(PIN_SENSE);  // built in: calibrated ADC reading in millivolts
    vsum += mv; if (mv < vmin) vmin = mv; if (mv > vmax) vmax = mv;
  }
  pinMode(PIN_SENSE, INPUT);                        // hand the pin back to the digital input after the ADC used it

  Serial.printf("SENSE SCAN (GPIO34): LOW %.1f%% of 1 s, %lu changes (about %lu Hz), longest LOW %.2f ms\n",
                100.0f * lows / N, static_cast<unsigned long>(changes), static_cast<unsigned long>(changes / 2),
                longestRun * STEP_US / 1000.0f);
  Serial.printf("            pin voltage: min %lu mV, average %lu mV, max %lu mV (expect a steady ~3180 mV)\n",
                static_cast<unsigned long>(vmin), static_cast<unsigned long>(vsum / 1000), static_cast<unsigned long>(vmax));
  if (longestRun * STEP_US >= SENSE_DEBOUNCE_MS * 1000 && !estopLatched) tripEstop();  // same rule as the loop
}

// t and b go through here so the checks live in one place.
void turnOn(Light which) {
  if (estopLatched) { Serial.println("NO: E-stop latched. Restore motion power, then type r."); return; }
  if (!senseHigh()) { Serial.println("NO: no motion power, so U5 has no 5 V and the lights can't work."); return; }
  lightOn = which;                       // choosing one light turns the other off (applyLights writes it 0)
  applyLights();
  Serial.printf("%s light on at %u%%\n", lightName(), percent);
}

void handleKey(char c) {
  switch (c) {
    case 't': turnOn(Light::Top);  break;
    case 'b': turnOn(Light::Back); break;
    case 'o': lightOn = Light::Off; applyLights(); Serial.println("both lights off"); break;
    case '1': case '2': case '3': case '4': case '5': case '6': case '7': case '8': case '9':
      percent = static_cast<uint8_t>((c - '0') * 10);   // '3' - '0' = 3 -> 30%
      if (!estopLatched) applyLights();
      Serial.printf("brightness = %u%%\n", percent);
      break;
    case 'f':
      percent = 100;
      if (!estopLatched) applyLights();
      Serial.println("brightness = 100%");
      break;
    case 'r':
      if (!estopLatched) { Serial.println("nothing to reset"); break; }
      if (!senseHigh())  { Serial.println("NO: motion power still missing (GPIO34 LOW)."); break; }
      estopLatched = false;              // lights stay off: you must press t or b again on purpose
      Serial.println("E-stop cleared. Lights are still off: press t or b.");
      break;
    case 'p': printStatus(); break;
    case 's': senseScan(); break;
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
  pinMode(PIN_SERVO, OUTPUT); digitalWrite(PIN_SERVO, LOW);  // no servo pulses
  pinMode(PIN_TOP, OUTPUT);   digitalWrite(PIN_TOP, LOW);    // lights off until the PWM takes over
  pinMode(PIN_BACK, OUTPUT);  digitalWrite(PIN_BACK, LOW);
  pinMode(PIN_SENSE, INPUT);                                 // R15 on the board pulls it LOW

  Serial.begin(115200);
  delay(200);                                                // setup only: let the USB-serial link settle
  Serial.println();
  Serial.println("SmartQC light bench test (top GPIO23, back GPIO19, 25 kHz, 11-bit)");

  // 2. Hand both light pins to the LEDC PWM hardware, at duty 0 (off).
  bool okTop  = ledcAttachChannel(PIN_TOP,  LIGHT_HZ, LIGHT_BITS, CH_TOP);
  bool okBack = ledcAttachChannel(PIN_BACK, LIGHT_HZ, LIGHT_BITS, CH_BACK);
  if (!okTop || !okBack) {
    Serial.printf("ERROR: LEDC setup failed (top=%d back=%d). Lights disabled.\n", okTop, okBack);
    estopLatched = true;                 // refuse every light command
  }
  ledcWrite(PIN_TOP, 0);
  ledcWrite(PIN_BACK, 0);

  Serial.printf("motion power: %s\n", senseHigh() ? "present (GPIO34 HIGH)" : "MISSING (GPIO34 LOW) -> E-stop will latch");
  printHelp();
}

void loop() {
  checkSense();                          // safety first, every pass
  while (Serial.available() > 0) handleKey(static_cast<char>(Serial.read()));
}
