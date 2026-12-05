# SmartQC lab log

## 2026-11-01
- Done: Git setup, private repo, folder structure, .gitignore, conda env (smartqc)
- Problems: PowerShell vs Anaconda Prompt; `cd` needs /d to change drive
- Next: PyTorch with CUDA, connect VS Code to the environment
# 2026-11-01: Installed PyTorch 2.15.0+cu134 and Ultralytics 8.4.197; GPU detection test on bus.jpg works (8 ms); VS Code linked to smartqc.- 2026-11-01: Installed PyTorch 2.15.0+cu134 and Ultralytics 8.4.197; GPU detection test on bus.jpg works (8 ms); VS Code linked to smartqc.
#Day One target finished

## 2026-12-05: Rev E carrier board bench test, all loads pass
- Done: ESP32 #3 and TMC2209 #3 on the Rev E board, 24 V PSU, firmware bench tests in `firmware/src/bench/`.
  - Stepper (`stepper_test`): 17HS8401 turns one full turn forward and one back (1600 steps at 200 steps/s), repeated;
    driver enables and disables cleanly (shaft holds / turns freely). Vref 1.2 V (about 0.85 A).
  - Top and back lights (`light_test`): each at 100% for 30 s, both strips fully lit.
  - Fan: running.
  - Servo (`servo_test`, new): MG996R on J1 centres and sweeps 1000 -> 2000 -> 1500 us smoothly.
  - Sense line (GPIO34): clean, no LOW spikes, about 3.05 V average with motion power on.
- Problems: back light dark with odd readings (2.25 V, 12 V always) = LED- solder joint under the board had come
  undone; resoldered, fixed. Motor buzzing and USB link hangs on 30 Nov stopped after the PC monitor was unplugged from
  the same socket (ground loop suspected). Servo PWM writes at 50 Hz can stall the loop for up to 40 ms.
- Next: stepper at 400, 800 and 1200 steps/s; confirm the ground-loop cause (monitor A/B test, USB isolator); motor
  jitter while the ESP32 is in reset. Details of every open item: `docs/bench-open-issues.md`.