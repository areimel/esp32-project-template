# sim: host screenshots of the display code

Compiles the unmodified `lib/display` and `src/StatusView.cpp` on the host
against M5GFX's software renderer (no SDL, no window, no device) and writes PNGs
of the status, splash, hold and fatal screens. Layout only: it says nothing about
panel colours, brightness, refresh or touch.

    .venv/bin/python scripts/sim.py [board-id ...]   # PNGs land in .pio/sim/

It builds `env:sim` once per board that has a display in `boards/boards.yaml`
(board chosen by `SIM_BOARD`, version fixed to `0.0.0-sim`), runs
`program <board-id> <w> <h> <round> <mono> <outdir>`, and fails unless every PNG
has the board's size. `sim/main.cpp` implements `display::Screen` by PNG-encoding the
canvas (round panels get a mid-grey mask outside the circle), `sim/include/M5GFX.h`
only supplies `M5Canvas`, and `scripts/sim_build.py` drops `M5GFX.cpp` from the stock library.
Mono boards show the single splash frame and rate-limited pushes (`Display::tick`).

`sim/baseline/` holds the 240x135 sticks3 PNGs from before the layout refactor;
`scripts/sim.py --check-baseline` fails unless the sticks3 PNGs still match them byte for byte.
