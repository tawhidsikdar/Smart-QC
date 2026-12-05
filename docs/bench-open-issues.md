# SmartQC bench: open issues

Errors that are not solved yet, or whose cause is only a guess. Add new ones at the top.
When one is solved, move it to "Closed" with the date, what fixed it and how it was checked.

Hardware: Rev E carrier board, TMC2209 module, 17HS8401 motor (free shaft), 24 V PSU, ESP32-WROOM dev board.
Firmware: `firmware/src/bench/stepper_test.cpp` (env `stepper_test`), `firmware/src/bench/light_test.cpp` (env `light_test`),
`firmware/src/bench/servo_test.cpp` (env `servo_test`).
Board numbering: ESP32 #1 (died 28 Nov), #2 (retired 30 Nov), #3 (fitted 30 Nov, COM4). Driver #1 and #2 dead, #3 fitted.

## Open

### 13. Firmware: a servo PWM write can stall the loop for up to 40 ms (5 Dec)
- Seen: `servo_test` (GPIO18, LEDC 50 Hz, 16-bit). The first sweep wrote the duty every 2 ms and ran about 20x slower
  than designed. Measured with micros() around `ledcWrite()`: 17 us when the previous update had already been applied,
  but 23.7 ms at boot and up to 39.99 ms during a sweep. The core waits for the pending duty update to take effect at the
  end of a PWM period; at 25 kHz (lights) that is invisible, at 50 Hz it is one or two 20 ms periods.
- Fixed in the bench test: the sweep position is computed from elapsed time and written once per 20 ms frame
  (1000 -> 2000 -> 1500 us now takes 2.9 s as designed). Idle loop speed: about 114,000 passes per second.
- Still open for the real firmware: write the servo only when its target changes and at most once per frame, or move the
  servo to MCPWM / a separate task, so a servo update can never delay the GPIO34 E-stop check and `forceStop()` by 40 ms.
  (The E-stop still cuts motion power in hardware; this is about software reaction time.)

### 12. Suspected common cause: the PC monitor on the same mains socket (ground loop) (30 Nov)
- Seen: motor only buzzed (item 11) and the USB link hung (item 10). After the monitor was unplugged from the same mains
  socket as the rig, the motor turned correctly: 1600 steps forward and back at 200 steps/s, several times, and the
  USB link stayed up.
- Likely mechanism (not proven yet): if the monitor is connected to the laptop by a video cable, there are two ground
  paths between laptop and rig: the USB cable, and laptop -> monitor -> mains earth / Y-capacitors -> PSU -> board. That
  loop carries 50 Hz leakage and switching noise, and some of the driver's current returns through the thin USB ground.
  The result is a noisy voltage between ESP32 GND and board GND that adds to STEP, DIR and EN at the driver, and noise
  in the USB link itself. Fits items 1, 3, 4, 7, 9, 10 and 11.
- To prove it: plug the monitor back in and run the same move. If the buzz comes back, it is confirmed. Then try monitor
  plugged in but video cable out, to see whether the path is the video cable or the mains wiring.
- Fix options (team decision): USB isolator (ADuM3160 type) between PC and ESP32 for the bench and the final rig; decide
  the earthing of PSU V- and a single ground point on the board (Rev F).

### 10. USB-serial link hung right after the driver was enabled (30 Nov)
- Seen: ESP32 #3, 24 V on, driver #3 just enabled (holding at about 0.85 A, shaft resisted, heatsink cool). The next
  command (one turn) never arrived: the motor did not move, the PC script hung and could not be killed, and COM4 stayed
  "Access is denied" although Windows listed the CH9102 as OK. Only a USB replug (E-stop pressed first) cleared it.
- Suspect: noise from the driver's chopper current getting into the USB ground (same family as 3, 4, 7, 9).
  Not proven: it may also be a CH9102 driver problem on the PC.
- Happened again the same evening: after a move (driver ON, motor buzzing), opening COM4 failed with Windows error 31
  "A device attached to the system is not functioning" (the hang is in opening the port, not in the ESP32). The disable
  command never reached the ESP32; the E-stop was the only way to switch the driver off. Both times the driver was ON.
- Why it matters: the PC can lose control of the rig while the motor is powered. The E-stop must always be within reach.
- Next check: does it happen with the laptop on battery? With the driver ON but the motor unplugged (everything off to change)?

### 11. Motor buzzes but does not turn (30 Nov)
- Seen: driver #3, Vref 1.2 V, ESP32 sent 1600 steps at 400 steps/s ("done: pos=1600"), motor only buzzed. Shaft resisted
  when enabled and turned freely when disabled.
- Master doc troubleshooting row: "Motor buzzes or jumps -> a coil pair split across T4 and T5 -> re-check the pairs".
  Other suspects: a broken board path 42U-42X to T4/T5, or one dead driver phase.
- Note: dead driver #2 also showed 0 V across T4/T5 when enabled; the board-path beep check was never done, so the board
  path is a common suspect for both.
- Update 30 Nov: after the monitor was unplugged (item 12) the motor turned correctly both ways, so the wiring and the
  board path are fine. Keep open until the item 12 test confirms the cause.

### 1. Motor jitters while the ESP32 is held in reset, although EN reads 3.3 V (30 Nov)
- Seen: ESP32 #3, driver #3, Vref 1.2 V, 24 V on, E-stop out. Holding the ESP32's EN/RST button makes the motor jitter
  the whole time it is held. 37S (EN) measured 3.3 V during the hold. Heatsink stayed cool.
- Why it matters: with EN HIGH the TMC2209 outputs should be off, so the motor cannot move. Jitter means coil current.
- Main suspect: the driver is enabled even with EN HIGH (EN not reaching the chip, or the module ignores it). While the
  ESP32 runs, STEP is held LOW, so an enabled driver just holds still. In reset, STEP (GPIO26) floats and noise becomes steps.
- Other suspect: EN dips LOW in short pulses that a meter cannot show.
- Checked 30 Nov: with the ESP32 running and driver OFF (EN HIGH), the shaft turns freely by hand, so EN does switch the
  driver off when the ESP32 drives it. That makes "driver ignores EN" unlikely. Leading suspect now: during reset EN is held
  only by R1 (10k) and dips LOW in short spikes (noise coupled from the floating STEP/DIR lines or motor wiring), too short
  for a meter to show. Each dip enables the driver while STEP noise makes steps.
- Next checks: measure EN on the module's own pin (not the socket) during reset; scope 37S during reset if available;
  repeat the reset hold with a spare 10k across R1 (6AA-10AA) and see if the jitter stops.
- Why it matters for the real machine: the ESP32 also lets go of its pins on brown-out, a crash, a freeze, or when a serial
  program toggles DTR/RTS. In all of those the motor must stay still ("fail stopped").
- Design note for Rev F: STEP and DIR have no pull-down, so they float whenever the ESP32 is in reset, frozen or unplugged.

### 2. USB link lost about 5 s after the E-stop was pressed (30 Nov)
- Seen: 5-minute watch log. E-stop pressed at 293.6 s (firmware latched), COM4 gone at 299.2 s, CH9102 no longer listed.
- Unknown: whether the USB cable was unplugged by hand or the link dropped by itself.

### 3. ESP32 freezes when SW1 (mains to PSU) is switched on with USB plugged in (28-30 Nov)
- Seen with ESP32 #1/#2, also with no driver fitted. Silent, no reboot text, pins released; only a USB replug recovers it.
  With 24 V already on, the ESP32 boots and runs normally.
- This is the suspected start of the driver #2 failure (ESP32 frozen -> EN floated to 2.2 V -> driver self-enabled).
- Workaround in use: SW1 on before USB in. Not retested with ESP32 #3 (stage 0 skipped).
- Suspects: ground loop / earth bond of PSU V-, laptop charger ground, ESP32-to-board ground resistance.

### 4. USB drops 0.6 s and the ESP32 restarts when motion power comes on (30 Nov)
- Seen once in stage 0 with ESP32 #2. Unclear whether SW1 or the E-stop twist caused it.
- Reproduced 30 Nov with ESP32 #3: twisting the E-stop out dropped COM4 for 0.6 s. The ESP32 did NOT restart this time
  (its E-stop latch, which a restart clears, was still set afterwards), so it is the USB link that falls over.
- Suspects: the inrush/current step when +24V_M switches on, coupled into USB ground (same family as 3, 7, 9).

### 5. GPIO25 (EN) output died on two ESP32s after driver failures (28 Nov, 30 Nov)
- ESP32 #1 on 28 Nov. ESP32 #2 on 30 Nov: D25 3.04 V with driver out while 3V3 = 3.36 V (about 95k leak to GND);
  it also got hot once and could no longer enter download mode (wrong boot mode 0x13 even with BOOT held).
- Cause unknown. Rev F suggestion (team decision): 1 kOhm in series in EN, STEP and DIR.

### 6. Sense line (GPIO34) reads about 2.7 V instead of 3.18 V at 24 V
- Suspect: R6 is still the Rev D 15k instead of 18k.
- Next check: 35T to GND with everything unpowered and cable M off; read R6's value.

### 7. Short LOW spikes on GPIO34 (sense)
- light_test sense scan: 0.02-0.12 ms LOW spikes, 1-4 % of the time, about 560-1360 Hz; pin min about 0.14 V.
- Harmless to the 5 ms debounce, but points to ground bounce or a ground loop between ESP32 and board.
- 5 Dec rerun (ESP32 #3, monitor state not confirmed): LOW 0.0 %, 10 changes in 1 s, longest LOW 0.02 ms; pin min 2848 mV,
  average 3054 mV, max 3160 mV. Much cleaner than 30 Nov. Supports the ground-loop idea in item 12, and the average is now
  close to the 3180 mV design value, so item 6 (R6) may be smaller than it looked.
- Next checks: ESP32 GND to T8/T13 resistance, PSU V- earth bond, repeat the scan with the laptop on battery.

### 8. Dead driver #2 got very hot whenever USB was unplugged with 24 V on
- Suspect: back-feed from the sense line (~3 V) through GPIO34's protection diode into the unpowered 3V3 rail, which then
  half-powers VIO, PDN and R1. Could half-power a healthy driver too.
- Next check: driver out, USB out, 24 V on: measure 42Y (VIO), 37S (EN), 6AE (3V3). Design value 0 V. Repeat with the
  sense wire off. If confirmed, it needs a Rev F fix.

### 9. CH9102 USB chip dropped out once with Windows error 31 (30 Nov)
- Recovered by replugging. Possibly related to 3, 4 and 7.

## Closed

### 14. Back light: odd readings (2.25 V, then "12 V all the time") - closed 5 Dec
- Seen: user read 2.25 V "always" on the back light, later 12 V continuously. Gate side was correct with the light off:
  U5 pin 14 (22R) 5.0 V, U5 pin 12 (24R) 0.16 V, Q2 gate (42AE) 0 V.
- Cause: the back strip's ground-side (LED-) solder joint under the board had come undone; the +12V pad was still
  soldered. Rev E switches the strips on the low side, so strip + (T12, 48AE) reads 12 V at all times by design, and
  with LED- open the strip cannot light and the LED- node floats (odd values such as 2.25 V). The 30 Nov light test
  passed, so the joint failed after that.
- Fixed: joint resoldered. Checked: `light_test` top then back at 100% for 32 s each; user confirmed both strips lit
  ("the board is perfect"). LED- on-state voltage was not reported.
- Remember: the strip's "GND" pad is a switched ground. With the light OFF it does not read 0 V against board GND.
