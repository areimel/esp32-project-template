# sim: host screenshots of the display code

Compiles the unmodified `lib/display` and `src/StatusView.cpp` on the host
against M5GFX's software renderer (no SDL, no window, no device) and writes PNGs
of the status, splash, hold and fatal screens. Layout only: it says nothing about
panel colours, brightness, refresh or touch.

    .venv/bin/python scripts/sim.py [board-id ...]   # PNGs land in .pio/sim/

It builds `env:sim` once per board that has a display in `boards/boards.yaml`
(board chosen by `SIM_BOARD`, version fixed to `0.0.0-sim`), runs
`program <board-id> <w> <h> <round> <mono> <outdir>`, and fails unless every PNG
has the board's size. `sim/include/M5GFX.h` stands in for the panel (a sprite)
and `scripts/sim_build.py` drops `M5GFX.cpp` from the stock library.

`sim/baseline/` holds the 240x135 sticks3 PNGs from before the layout refactor;
compare with `cmp` or `sha256sum`. The display code is fixed at 240x135 for now,
so other sizes render but are not laid out for them yet.
