"""
camera_shop_test.py - SmartQC test for ANY USB webcam, before you buy it.

What it does (in order):
  1. Opens the camera and asks for MJPG, 1920 x 1080, 30 fps (in that order).
  2. Prints what the driver claims (get) next to what the frames really are.
  3. Shows a live view with three meters: brightness, clipped %, sharpness.
  4. Lets you switch auto modes off and step exposure, gain, focus and
     white balance with single keys, reading every value back.
  5. Measures stability (100 frames), fps, and a dark frame on request.
  6. Asks you a few yes/no questions at the end and writes a report folder.

Needs only OpenCV and NumPy (the smartqc conda env has both).
Run from Anaconda Prompt:
    conda activate smartqc
    python camera_shop_test.py --scan              (which camera numbers exist)
    python camera_shop_test.py --index 1 --name c922_shop

Keys in the live window are listed in KEYS below and printed at start.
"""

import argparse                      # built into Python: reads --index etc.
import json                          # built into Python: writes report.json
import threading                     # built into Python: read with a timeout
import time                          # built into Python: timing and fps
from datetime import datetime        # built into Python: report folder name
from pathlib import Path             # built into Python: file paths

import cv2                           # OpenCV (package)
import numpy as np                   # NumPy (package)

# ---------------------------------------------------------------- settings (ours)
WANT_W, WANT_H, WANT_FPS = 1920, 1080, 30     # the mode SmartQC needs
READ_TIMEOUT_S = 2.0                 # no frame for this long = camera lost
STABILITY_FRAMES = 100               # Stage 3 Done-when uses 100 photos
STABILITY_LIMIT = 2.0                # worst frame within +-2 brightness
FPS_PASS = 27.0                      # "about 30 fps" at 1080p
CLIP_LEVEL = 250                     # pixel >= 250 counts as clipped
DARK_LEVEL = 60                      # in the dark test, pixel >= 60 = bright dot
MAX_VIEW_W = 1280                    # shrink the preview so it fits a laptop
AE_CANDIDATES = [0.25, 0.75, 0, 1, 3]  # numbers backends use for auto-exposure

BACKENDS = {"dshow": cv2.CAP_DSHOW, "msmf": cv2.CAP_MSMF, "any": cv2.CAP_ANY}

# Properties we read back. -1 from get() usually means "not supported".
PROPS = {
    "FRAME_WIDTH": cv2.CAP_PROP_FRAME_WIDTH,
    "FRAME_HEIGHT": cv2.CAP_PROP_FRAME_HEIGHT,
    "FPS": cv2.CAP_PROP_FPS,
    "FOURCC": cv2.CAP_PROP_FOURCC,
    "AUTO_EXPOSURE": cv2.CAP_PROP_AUTO_EXPOSURE,
    "EXPOSURE": cv2.CAP_PROP_EXPOSURE,
    "GAIN": cv2.CAP_PROP_GAIN,
    "BRIGHTNESS": cv2.CAP_PROP_BRIGHTNESS,
    "CONTRAST": cv2.CAP_PROP_CONTRAST,
    "SATURATION": cv2.CAP_PROP_SATURATION,
    "SHARPNESS": cv2.CAP_PROP_SHARPNESS,
    "AUTOFOCUS": cv2.CAP_PROP_AUTOFOCUS,
    "FOCUS": cv2.CAP_PROP_FOCUS,
    "AUTO_WB": cv2.CAP_PROP_AUTO_WB,
    "WB_TEMPERATURE": cv2.CAP_PROP_WB_TEMPERATURE,
    "ZOOM": cv2.CAP_PROP_ZOOM,
    "BACKLIGHT": cv2.CAP_PROP_BACKLIGHT,
}

KEYS = """
 s       open the driver settings window (DirectShow): look at the Auto ticks
 [  ]    exposure one step darker / brighter (DirectShow: 2^step seconds)
 x       try the next auto-exposure 'off' candidate (0.25, 0.75, 0, 1, 3)
 g  G    gain down / up
 a       autofocus on/off
 ,  .    focus down / up (steps of 5)
 w       auto white balance on/off
 t  T    white balance temperature down / up (200 K)
 m       stability test: 100 frames, worst brightness change and real fps
 d       dark test: cover the lens fully first
 p       save a clean full-size PNG snapshot
 r       release and reopen (after replug, or to see what the camera remembered)
 q  Esc  quit, answer the questions, write the report
"""


# ---------------------------------------------------------------- helpers (ours)
def fourcc_text(value):
    """Turn the FOURCC number from get() into 4 letters, e.g. 'MJPG'."""
    v = int(value) & 0xFFFFFFFF                     # guard negative numbers
    return v.to_bytes(4, "little").decode("ascii", errors="replace")


def read_props(cap):
    """Ask the driver for every property. Returns {name: value}."""
    return {name: cap.get(pid) for name, pid in PROPS.items()}


def print_props(title, props):
    print(f"\n--- {title} ---")
    for name, value in props.items():
        shown = fourcc_text(value) if name == "FOURCC" else f"{value:g}"
        note = "   (-1: not supported?)" if value == -1 else ""
        print(f"  {name:15} {shown}{note}")


def read_with_timeout(cap, timeout=READ_TIMEOUT_S):
    """cap.read() in a helper thread, so an unplugged camera can't freeze us.
    Returns (frame or None, status text)."""
    box = {}

    def work():                                     # runs in the helper thread
        box["r"] = cap.read()

    t = threading.Thread(target=work, daemon=True)  # daemon: never blocks exit
    t.start()
    t.join(timeout)
    if t.is_alive():
        return None, "timeout"                      # read is stuck
    ok, frame = box.get("r", (False, None))
    if not ok or frame is None:
        return None, "no frame"
    return frame, "ok"


def meters(frame):
    """The three meters from Lesson 3.2, on one frame."""
    gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
    brightness = float(gray.mean())                         # 0..255
    clipped = float((gray >= CLIP_LEVEL).mean() * 100.0)    # percent
    h, w = gray.shape
    centre = gray[h // 4: 3 * h // 4, w // 4: 3 * w // 4]   # middle half
    sharpness = float(cv2.Laplacian(centre, cv2.CV_64F).var())
    return brightness, clipped, sharpness


def open_camera(index, backend):
    """Open and ask for the SmartQC mode in the right order."""
    cap = cv2.VideoCapture(index, BACKENDS[backend])
    if not cap.isOpened():
        return None, {}, {}
    before = read_props(cap)                        # what it had on arrival
    cap.set(cv2.CAP_PROP_FOURCC, cv2.VideoWriter_fourcc(*"MJPG"))  # 1st
    cap.set(cv2.CAP_PROP_FRAME_WIDTH, WANT_W)                      # 2nd
    cap.set(cv2.CAP_PROP_FRAME_HEIGHT, WANT_H)                     # 3rd
    cap.set(cv2.CAP_PROP_FPS, WANT_FPS)                            # 4th
    after = read_props(cap)
    return cap, before, after


def step_prop(cap, pid, delta, log, name):
    """Read a property, change it by delta, read it back, log the result."""
    now = cap.get(pid)
    if now == -1:
        print(f"{name}: not supported by this camera/backend (get = -1)")
        log.append({"t": time.time(), "action": f"{name} step", "result": "unsupported"})
        return
    target = round(now) + delta
    said = cap.set(pid, target)
    back = cap.get(pid)
    print(f"{name}: {now:g} -> asked {target:g}, set() said {said}, get() now {back:g}")
    log.append({"t": time.time(), "action": f"{name} {now:g}->{target:g}",
                "set_returned": bool(said), "get_after": back})


def toggle_prop(cap, pid, log, name):
    """Flip an on/off property (1 <-> 0) and read it back."""
    now = cap.get(pid)
    target = 0 if now >= 0.5 else 1
    said = cap.set(pid, target)
    back = cap.get(pid)
    print(f"{name}: {now:g} -> asked {target}, set() said {said}, get() now {back:g}")
    log.append({"t": time.time(), "action": f"{name} {now:g}->{target}",
                "set_returned": bool(said), "get_after": back})


def stability_test(cap):
    """100 frames of a still scene: worst brightness change and real fps."""
    print(f"\nStability test: keep everything still for about 4 s ...")
    means = []
    t0 = time.monotonic()
    for _ in range(STABILITY_FRAMES):
        frame, status = read_with_timeout(cap)
        if frame is None:
            print(f"  stopped early: {status}")
            return None
        means.append(meters(frame)[0])
    elapsed = time.monotonic() - t0
    arr = np.array(means)
    median = float(np.median(arr))
    worst = float(np.max(np.abs(arr - median)))
    result = {
        "frames": len(means), "median_brightness": round(median, 2),
        "worst_change": round(worst, 2), "min": round(float(arr.min()), 2),
        "max": round(float(arr.max()), 2), "fps": round(len(means) / elapsed, 1),
        "exposure": cap.get(cv2.CAP_PROP_EXPOSURE), "gain": cap.get(cv2.CAP_PROP_GAIN),
        "auto_exposure": cap.get(cv2.CAP_PROP_AUTO_EXPOSURE),
        "pass_stability": worst <= STABILITY_LIMIT,
        "pass_fps": len(means) / elapsed >= FPS_PASS,
    }
    print(f"  median {median:.1f}, worst +-{worst:.2f} "
          f"({'PASS' if result['pass_stability'] else 'FAIL'}, limit {STABILITY_LIMIT}), "
          f"fps {result['fps']} ({'PASS' if result['pass_fps'] else 'FAIL'}, need {FPS_PASS})")
    print(f"  at exposure {result['exposure']:g}, gain {result['gain']:g}")
    return result


def dark_test(frame):
    """Lens fully covered: count bright dots (stuck/hot pixels)."""
    gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
    result = {"mean": round(float(gray.mean()), 2), "max": int(gray.max()),
              "bright_dots": int((gray >= DARK_LEVEL).sum())}
    print(f"\nDark test: mean {result['mean']}, max {result['max']}, "
          f"pixels >= {DARK_LEVEL}: {result['bright_dots']} "
          "(0 to a few = fine; clusters or lines = walk away)")
    return result


def draw_overlay(view, lines, colour=(0, 255, 0)):
    """Text with a black outline so it reads on any background."""
    y = 28
    for line in lines:
        cv2.putText(view, line, (10, y), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 0, 0), 4)
        cv2.putText(view, line, (10, y), cv2.FONT_HERSHEY_SIMPLEX, 0.7, colour, 2)
        y += 28


def ask(question):
    """y / n / s(kip) question in the console."""
    while True:
        a = input(f"{question} [y/n/s]: ").strip().lower()
        if a in ("y", "n", "s"):
            return {"y": "yes", "n": "no", "s": "skipped"}[a]


def scan(backend):
    """Try camera numbers 0-4 and say which ones open."""
    print(f"Scanning camera numbers 0-4 on '{backend}' ...")
    for i in range(5):
        cap = cv2.VideoCapture(i, BACKENDS[backend])
        if cap.isOpened():
            frame, status = read_with_timeout(cap)
            size = f"{frame.shape[1]}x{frame.shape[0]}" if frame is not None else status
            print(f"  {i}: opens, first frame {size}")
        else:
            print(f"  {i}: nothing")
        cap.release()


# ---------------------------------------------------------------- main program
def main():
    parser = argparse.ArgumentParser(description="SmartQC camera shop test")
    parser.add_argument("--index", type=int, default=0, help="camera number")
    parser.add_argument("--backend", choices=BACKENDS, default="dshow")
    parser.add_argument("--name", default="camera", help="label for the report folder")
    parser.add_argument("--scan", action="store_true", help="list camera numbers and exit")
    args = parser.parse_args()

    if args.scan:
        scan(args.backend)
        return

    out = Path("camera_test_reports") / f"{args.name}_{datetime.now():%Y%m%d_%H%M%S}"
    report = {"name": args.name, "index": args.index, "backend": args.backend,
              "opencv": cv2.__version__, "started": datetime.now().isoformat(timespec="seconds"),
              "actions": [], "stability": [], "dark": [], "snapshots": [], "reopens": []}

    cap, before, after = open_camera(args.index, args.backend)
    if cap is None:
        print(f"Camera {args.index} did not open on '{args.backend}'. "
              "Try --scan, another --index, or --backend msmf.")
        return
    out.mkdir(parents=True, exist_ok=True)          # only once the camera opened
    print_props("BEFORE asking (what the camera had)", before)
    print_props("AFTER asking for MJPG 1920x1080 30fps (driver's claim)", after)
    report["props_before"], report["props_after"] = before, after

    frame, status = read_with_timeout(cap)
    if frame is None:
        print(f"Camera opened but gave no frame ({status}).")
        report["first_frame"] = status
    else:
        h, w = frame.shape[:2]
        print(f"\nREAL first frame: {w} x {h}  (must be {WANT_W} x {WANT_H})")
        report["first_frame"] = f"{w}x{h}"
    print(KEYS)

    ae_i = 0                          # which auto-exposure candidate is next
    stamps = []                       # frame times for the live fps number
    last_frame, lost_since = frame, None
    win = "SmartQC camera test (q to quit)"

    while True:
        if lost_since is None:
            frame, status = read_with_timeout(cap)
        else:
            frame, status = None, "lost"            # don't touch a lost camera until r
        now = time.monotonic()
        if frame is not None:
            last_frame, lost_since = frame, None
            stamps = (stamps + [now])[-30:]
        elif lost_since is None:
            lost_since = now
            print(f"\n!! No frame ({status}). Camera lost? Replug, then press r.")
            report["actions"].append({"t": time.time(), "action": "camera lost", "result": status})

        if last_frame is None:
            key = cv2.waitKey(200) & 0xFF
        else:
            b, c, s = meters(last_frame)
            fps = (len(stamps) - 1) / (stamps[-1] - stamps[0]) if len(stamps) > 1 else 0.0
            g = lambda pid: cap.get(pid)
            h, w = last_frame.shape[:2]
            lines = [f"{w}x{h}  live fps {fps:4.1f}",
                     f"brightness {b:6.1f}   clipped {c:5.2f}%   sharpness {s:8.1f}",
                     f"AE {g(cv2.CAP_PROP_AUTO_EXPOSURE):g}  EXP {g(cv2.CAP_PROP_EXPOSURE):g}  "
                     f"GAIN {g(cv2.CAP_PROP_GAIN):g}",
                     f"AF {g(cv2.CAP_PROP_AUTOFOCUS):g}  FOCUS {g(cv2.CAP_PROP_FOCUS):g}  "
                     f"AWB {g(cv2.CAP_PROP_AUTO_WB):g}  WB {g(cv2.CAP_PROP_WB_TEMPERATURE):g}"]
            view = last_frame.copy()                       # never draw on the real frame
            if view.shape[1] > MAX_VIEW_W:
                scale = MAX_VIEW_W / view.shape[1]
                view = cv2.resize(view, None, fx=scale, fy=scale)
            if lost_since is not None:
                lines.append(f"CAMERA LOST {now - lost_since:.0f} s ago - replug, press r")
                draw_overlay(view, lines, (0, 0, 255))
            else:
                draw_overlay(view, lines)
            cv2.imshow(win, view)
            key = cv2.waitKey(1 if lost_since is None else 50) & 0xFF

        acts = report["actions"]
        if key in (ord("q"), 27):
            break
        elif key == ord("s"):
            cap.set(cv2.CAP_PROP_SETTINGS, 1)
        elif key == ord("["):
            step_prop(cap, cv2.CAP_PROP_EXPOSURE, -1, acts, "EXPOSURE")
        elif key == ord("]"):
            step_prop(cap, cv2.CAP_PROP_EXPOSURE, +1, acts, "EXPOSURE")
        elif key == ord("x"):
            cand = AE_CANDIDATES[ae_i % len(AE_CANDIDATES)]
            ae_i += 1
            said = cap.set(cv2.CAP_PROP_AUTO_EXPOSURE, cand)
            back = cap.get(cv2.CAP_PROP_AUTO_EXPOSURE)
            print(f"AUTO_EXPOSURE candidate {cand}: set() said {said}, get() now {back:g}"
                  " -> now do the cover test to see if auto is really off")
            acts.append({"t": time.time(), "action": f"AUTO_EXPOSURE candidate {cand}",
                         "set_returned": bool(said), "get_after": back})
        elif key == ord("g"):
            step_prop(cap, cv2.CAP_PROP_GAIN, -8, acts, "GAIN")
        elif key == ord("G"):
            step_prop(cap, cv2.CAP_PROP_GAIN, +8, acts, "GAIN")
        elif key == ord("a"):
            toggle_prop(cap, cv2.CAP_PROP_AUTOFOCUS, acts, "AUTOFOCUS")
        elif key == ord(","):
            step_prop(cap, cv2.CAP_PROP_FOCUS, -5, acts, "FOCUS")
        elif key == ord("."):
            step_prop(cap, cv2.CAP_PROP_FOCUS, +5, acts, "FOCUS")
        elif key == ord("w"):
            toggle_prop(cap, cv2.CAP_PROP_AUTO_WB, acts, "AUTO_WB")
        elif key == ord("t"):
            step_prop(cap, cv2.CAP_PROP_WB_TEMPERATURE, -200, acts, "WB_TEMPERATURE")
        elif key == ord("T"):
            step_prop(cap, cv2.CAP_PROP_WB_TEMPERATURE, +200, acts, "WB_TEMPERATURE")
        elif key == ord("m"):
            res = stability_test(cap)
            if res:
                report["stability"].append(res)
        elif key == ord("d") and last_frame is not None:
            report["dark"].append(dark_test(last_frame))
        elif key == ord("p") and last_frame is not None:
            path = out / f"snap_{datetime.now():%H%M%S_%f}.png"
            cv2.imwrite(str(path), last_frame)              # PNG = lossless
            print(f"saved {path}")
            report["snapshots"].append(str(path))
        elif key == ord("r"):
            print("\nReopening ... (settings are NOT re-applied, so you see what it kept)")
            if lost_since is None:
                cap.release()                               # safe: not stuck
            cap, before, after = open_camera(args.index, args.backend)
            if cap is None:
                print("Did not reopen. Check the cable and press r again.")
                cap = cv2.VideoCapture()                    # empty, so the loop can go on
            else:
                print_props("REOPENED: what the camera kept", before)
                report["reopens"].append({"t": time.time(), "props": before})
            last_frame, lost_since, stamps = None, None, []

    cap.release()
    cv2.destroyAllWindows()

    print("\nNow answer what you SAW (y = yes, n = no, s = skip):")
    report["observed"] = {
        "driver_window_auto_ticks_can_be_cleared": ask("Driver window: Exposure, Focus and WB Auto ticks could all be cleared"),
        "exposure_steps_change_brightness": ask("Exposure steps changed brightness, and it stayed"),
        "cover_test_stays_dark": ask("Manual mode: half-covered lens stayed dark (did not recover by itself)"),
        "focus_changes_sharpness": ask("Focus steps changed sharpness, with one clear peak at 25-30 cm"),
        "wb_changes_colour": ask("WB temperature changed the white paper's colour, and it stayed"),
        "settings_kept_after_reopen_info": ask("INFO only: after r (reopen) the camera still had your manual values"),
        "manual_works_again_after_reopen": ask("After r (reopen), exposure steps worked again"),
        "unplug_reported_within_2s": ask("Unplugging showed CAMERA LOST within about 2 s"),
        "lens_clean_no_scratches": ask("Lens clean, no scratches or haze"),
        "cable_plug_clip_ok": ask("Cable, plug and clip/tripod thread undamaged"),
    }

    # Automatic verdicts from the numbers
    first_ok = report.get("first_frame") == f"{WANT_W}x{WANT_H}"
    best = min(report["stability"], key=lambda r: r["worst_change"], default=None)
    auto = {
        "frame_is_1920x1080": first_ok,
        "stability_within_2": bool(best and best["pass_stability"]),
        "fps_about_30": bool(best and best["pass_fps"]),
        "exposure_supported": report["props_after"].get("EXPOSURE", -1) != -1,
        "focus_supported": report["props_after"].get("FOCUS", -1) != -1,
        "wb_supported": report["props_after"].get("WB_TEMPERATURE", -1) != -1,
    }
    report["auto_checks"] = auto
    fails = [k for k, v in auto.items() if not v] + \
            [k for k, v in report["observed"].items() if v == "no" and not k.endswith("_info")]
    report["verdict"] = "PASS" if not fails else "FAIL"
    report["fails"] = fails

    (out / "report.json").write_text(json.dumps(report, indent=2))
    with open(out / "report.txt", "w") as f:
        f.write(f"SmartQC camera test - {args.name} - {report['started']}\n\n")
        for k, v in auto.items():
            f.write(f"{'PASS' if v else 'FAIL'}  {k}\n")
        for k, v in report["observed"].items():
            f.write(f"{v.upper():7} {k}\n")
        if best:
            f.write(f"\nBest stability run: {json.dumps(best)}\n")
        f.write(f"\nVERDICT: {report['verdict']}  {', '.join(fails)}\n")
    print(f"\nVERDICT: {report['verdict']}" + (f"  failed: {', '.join(fails)}" if fails else ""))
    print(f"Report written to {out.resolve()}")


if __name__ == "__main__":
    main()
