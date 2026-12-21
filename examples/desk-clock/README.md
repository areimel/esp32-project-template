# Desk clock example

A desk clock with NTP time and current weather, built on the template. It has
seven screens (four clock faces, weather, status and about) and runs from one
touch pad. It is board-agnostic: the faces draw through the shared display
layout, so another display board can run it with a new env.

Built by env `nmtv-clock` on the NMTech NM-TV-154 (`nmtv`, 240x240 ST7789).
See [docs/hardware/nmtv.md](../../docs/hardware/nmtv.md) for the board.

**Status: observed on one unit.** On 2026-12-21 the user saw all seven faces,
tap, double tap and the long-press actions work on an NM-TV-154, and the
firmware connected to WiFi, synced NTP and fetched weather (checked over USB
serial). Not yet checked: Improv provisioning, OTA, remembering the last face
across a reboot and the stale-weather age. Each item is listed in
[TODO.md](../../TODO.md#nm-tv-154-nmtv). A simulated screen is not a display
result.

## Screens and controls

The one touch pad is the only input:

| Gesture | Effect |
|---|---|
| Tap | Next screen |
| Double tap | Previous screen |
| Long press | The current screen's action (below) |

Screens in tap order:

| # | Screen | Long press |
|---|---|---|
| 1 | Big digital time | Toggle 12 h / 24 h |
| 2 | Analog clock | Toggle 12 h / 24 h |
| 3 | Word clock ("IT IS TWENTY PAST TEN") | Toggle 12 h / 24 h |
| 4 | Binary and bars | Toggle 12 h / 24 h |
| 5 | Weather (Open-Meteo, no API key) | Refresh now |
| 6 | Status (WiFi, IP, time sync, uptime) | none |
| 7 | About (chip, cores, MHz, flash, sketch size and free space, heap, PSRAM none, MAC, WiFi RSSI and SSID, reset reason, touch raw and baseline, brightness) | Cycle brightness |

The last screen shown and the 12/24 h choice are remembered across reboots.
Until the first NTP sync the clock shows "--:--" and "SYNCING". The weather
screen keeps the last good data with its age. Bluetooth is off in this example.

## Configuration

Edit [config.yaml](config.yaml), then rebuild. The example's sections are
checked by [config_schema.py](config_schema.py), which gives the limits. A bad
value fails the build with the key's path.

- `clock`: `timezone` (a POSIX TZ string, default `EST5EDT,M3.2.0,M11.1.0`,
  US Eastern), `format` (12 or 24), `ntp` (server host name).
- `weather`: `enabled`, `units` (`imperial` or `metric`), `refresh_min`.
- Shared sections (`wifi`, `ota`, `display`, `gestures`) follow the root
  [config.yaml](../../config.yaml). BLE is off.

Do not put a location in `config.yaml`: it is embedded in the firmware.

## Secrets: weather location

The weather screen needs a location. Put it in the gitignored `secrets.yaml`
(see `secrets.example.yaml` in the repository root) as two quoted decimal
strings:

```yaml
weather_lat: "40.7128"
weather_lon: "-74.0060"
```

Set both or neither. Missing values make the weather screen show
"SET LOCATION IN secrets.yaml". `secrets.yaml` also carries the OTA password
and any development WiFi credentials.

**A build made with `secrets.yaml` contains your coordinates. Do not publish
its binary or a release built from it.** Release and CI builds have no
`secrets.yaml`, so they ship without a location and with OTA off.

## Build and flash

```sh
.venv/bin/pio run -e nmtv-clock
.venv/bin/pio device list                 # identify the board first
.venv/bin/pio run -e nmtv-clock -t upload
```

Back up the stock firmware before the first upload. The board's licence and
the restore command are in [docs/hardware/nmtv.md](../../docs/hardware/nmtv.md#4-backup-and-restore-do-this-first).

The example is not in the web installer (no `index.json` entry), like
`sticks3-macro`; the board's default app is. WiFi is provisioned over Improv Serial from a serial client;
development builds may also take dev WiFi credentials from `secrets.yaml`.

## Testing

- Host tests: `.venv/bin/pio test -e native` runs the `test/test_clock_*`
  suites for the pure headers (`ClockMath.h`, `WordClock.h`, `WeatherCodes.h`,
  `WeatherParse.h`, `Pager.h`), and the touch-pad logic in
  `lib/input/src/TouchPad.h`.
- Compile: `.venv/bin/pio run -e nmtv-clock`.
- No simulator screens exist for these faces yet.

## Files

```
config.yaml           clock, weather and shared settings (embedded in firmware)
config_schema.py      validates the clock and weather sections
include/              pure headers, no hardware includes, host-tested
  Model.h               time, sync flag, weather snapshot, WiFi state, settings
  Face.h                one table of seven faces: name, draw, action
  Pager.h               next and previous screen, with wrap
  ClockMath.h           hand angles, 12/24 h text, binary digits and bar fractions
  WordClock.h           five-minute phrase and lit words
  WeatherCodes.h        WMO weather code to label and icon
  WeatherParse.h        Open-Meteo JSON to a weather snapshot (ArduinoJson)
src/
  main.cpp              wiring only: board, gesture, pager, face draw, settings
  FaceDigital.cpp       big digital time
  FaceAnalog.cpp        analog clock
  FaceWord.cpp          word clock
  FaceBinary.cpp        binary and bars
  FaceWeather.cpp       weather screen
  FaceWeatherIcon.cpp   vector weather icons
  FaceStatus.cpp        status screen (wraps src/StatusView.cpp)
  FaceAbout.cpp         about screen (one page)
  FaceKit.{h,cpp}       helpers shared by the faces
  Faces.cpp             the face table, in tap order
  SystemInfo.cpp        chip, memory and uptime numbers for About
  TimeSync.cpp          configTzTime and NTP
  Weather.cpp           FreeRTOS task on core 0 that fetches and caches the forecast
test/test_clock_*      host tests for include/
```

The status screen reuses `src/StatusView.cpp` through the env's
`build_src_filter`; it is not copied.

Rules for the faces:

- Each face draws from `Model` and sets request flags only. It does not touch
  the board, WiFi or the network.
- Faces draw in logical units through `layout()` and `draw::` so they scale to
  other panels.
- Weather runs in its own task so `loop()` never waits on the network.

## Adding another display board

1. Make sure the board has a row in `boards/boards.yaml` with a display.
2. Add a `[env:<id>-clock]` to `platformio.ini`, following `[env:sticks3-macro]`:
   set `extends` to the board's env, `custom_board`, `custom_config =
   examples/desk-clock/config.yaml`, and `build_src_filter` and `build_flags`
   to pull in `examples/desk-clock/src` and `include`.
3. Build it with `pio run -e <env>`. The faces take their size from the
   display, so check the layout on the panel.
4. Leave the new env out of the installer (`installer: false`) until someone
   has seen it on hardware.
