"""Build env:sim and render every display board's screens to PNG in .pio/sim/.

Usage: python scripts/sim.py [--check-baseline] [board-id ...]   (default: every board with a display)
Exits non-zero unless each expected PNG exists with the board's width and height.
--check-baseline also requires .pio/sim/sticks3-*.png to equal sim/baseline/*.png byte for byte.
"""
import os
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))

from config.boards import load_boards  # noqa: E402

SCREENS = ("status", "splash", "hold", "fatal")


def display_size(board):
    """(width, height, round, mono) or None. `display: true` is the legacy 240x135 panel."""
    d = board.get("display")
    if not d:
        return None
    if d is True:
        return 240, 135, False, False
    return d["width"], d["height"], bool(d.get("round", False)), bool(d.get("mono", False))


def png_size(path):
    data = Path(path).read_bytes()[:24]
    if data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR":
        raise ValueError("not a PNG")
    return struct.unpack(">II", data[16:24])


def pio_command():
    beside = Path(sys.executable).with_name("pio")
    return str(beside) if beside.exists() else (shutil.which("pio") or "pio")


def check_baseline(out):
    """Count sticks3 PNGs that differ from sim/baseline (240x135 must never change)."""
    failures = 0
    for want in sorted((ROOT / "sim/baseline").glob("sticks3-*.png")):
        got = out / want.name
        same = got.exists() and got.read_bytes() == want.read_bytes()
        failures += not same
        print(f"{'same' if same else 'DIFF'} {want.name} vs sim/baseline")
    return failures


def main(argv):
    baseline = "--check-baseline" in argv
    argv = [a for a in argv if a != "--check-baseline"]
    boards = load_boards(ROOT / "boards/boards.yaml")
    wanted = argv or [b for b in boards if display_size(boards[b])]
    out = ROOT / ".pio" / "sim"
    out.mkdir(parents=True, exist_ok=True)
    failures = 0
    for board_id in wanted:
        size = display_size(boards[board_id])
        if not size:
            print(f"{board_id}: no display, skipped")
            continue
        width, height, rnd, mono = size
        env = dict(os.environ, SIM_BOARD=board_id)
        build = subprocess.run([pio_command(), "run", "-e", "sim"], cwd=ROOT, env=env,
                               capture_output=True, text=True)
        if build.returncode:
            print(build.stdout[-3000:], build.stderr[-3000:], file=sys.stderr)
            print(f"{board_id}: build failed")
            failures += 1
            continue
        for stale in out.glob(f"{board_id}-*.png"):
            stale.unlink()
        run = subprocess.run([str(ROOT / ".pio/build/sim/program"), board_id, str(width), str(height),
                              str(int(rnd)), str(int(mono)), str(out)], cwd=ROOT)
        if run.returncode:
            print(f"{board_id}: program exited {run.returncode}")
            failures += 1
        for screen in SCREENS:
            png = out / f"{board_id}-{screen}.png"
            try:
                got = png_size(png)
            except (OSError, ValueError) as exc:
                print(f"FAIL {png.relative_to(ROOT)}: {exc}")
                failures += 1
                continue
            ok = got == (width, height)
            failures += not ok
            print(f"{'ok  ' if ok else 'FAIL'} {png.relative_to(ROOT)} {got[0]}x{got[1]}"
                  + ("" if ok else f" (expected {width}x{height})"))
    if baseline:
        failures += check_baseline(out)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
