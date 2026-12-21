# NMTech NM-TV-154 (ST7789): hardware reference

Reference for the `nmtv` board row and the `nmtv-clock` example
([examples/desk-clock](../../examples/desk-clock/README.md)). It was written
from a unit in hand, a vendor schematic and the vendor's developer article.
**Only the identification facts were observed. The panel, backlight, panel power
and touch pad have not been observed with this firmware.** See
[Not verified on hardware](#not-verified-on-hardware).

## 1. Which board do I have?

The NM-TV-154 is a 1.54-inch 240x240 colour desk clock sold as a "NerdMiner"
(NMMiner) device. Sellers include NMTech and resellers such as
Heltec and Meshnology. Check for a 240x240 panel with a single touch pad on the
front and a USB-serial port.

The stock firmware is NMMiner v1.8.26. Over serial it reports the board model
as `nm tv 154`. **It is licensed per device.** Flashing this template removes
the stock firmware, and the only way back is to write back a full flash backup
(section 4). Take the backup before the first flash.

## 2. Hardware

| Item | Value | Source |
|---|---|---|
| Module | ESP32-WROOM-32E-N4 (no PSRAM) | schematic |
| Chip | ESP32-D0WD-V3, revision 3.1 | observed, esptool, 2026-12-21 |
| Cores and clock | 2 cores, 240 MHz, 40 MHz crystal | observed, esptool, 2026-12-21 |
| Radio | WiFi 2.4 GHz; Bluetooth Classic and BLE | observed, esptool, 2026-12-21 |
| Flash | 4 MB (manufacturer 0x68, device 0x4016) | observed, esptool, 2026-12-21 |
| PSRAM | none | schematic (the -N4 module has none) |
| USB serial | CH340, USB ID 1a86:7523 | observed, USB ID |
| Display | 1.54" ST7789, 240x240 colour, SPI | schematic |
| Touch | one capacitive pad "TC" on IO32 (touch channel T9) | schematic |
| Backlight | IO19, active low | schematic |
| Panel power | IO21, active low | schematic |
| Buzzer, speaker, I2S | none | schematic |
| SD card | none | schematic |
| Battery | none | schematic |
| IMU, light sensor | not on the schematic; net `VN` on IO39 has an unknown purpose | schematic |

No battery, sound or SD capability is claimed. The SRAM size is the chip's
datasheet figure and was not measured here.

### Stock partition table

Read from the stock firmware (offsets and sizes as reported):

| Name | Type | Offset | Size |
|---|---|---|---|
| nvs | data | 0x9000 | 20 KB |
| otadata | data | 0xe000 | 8 KB |
| app0 | app | 0x10000 | 3904 KB |
| spiffs | data | not recorded | 64 KB |
| coredump | data | not recorded | 64 KB |

The template's `nmtv` env uses `min_spiffs.csv` instead: two OTA app slots of
about 1.9 MB each. Flashing it replaces the stock partition table.

## 3. Pin table

Pins are from the vendor schematic. None of them has been checked against a
running board. The `nmtv` row in [boards/boards.yaml](../../boards/boards.yaml)
holds the same values.

| Function | GPIO | Notes |
|---|---|---|
| LCD MOSI | 13 | SPI host 2 |
| LCD SCK | 14 | SPI host 2 |
| LCD CS | 15 | |
| LCD DC | 2 | Data or command |
| LCD MISO | none (-1) | write-only panel |
| LCD RST | none (-1) | tied to the chip EN line |
| Backlight | 19 | active low |
| Panel power | 21 | active low; driven on before the panel is initialised |
| Touch pad | 32 | ESP32 touch channel T9, read with `touchRead` |
| BOOT | 0 | strapping pin; the template does not use it as a button |
| Unknown net | 39 | net `VN`; not used |

The panel is driven at 40 MHz (`spi.hz`). That figure is unverified too.

## 4. Backup and restore (do this first)

The stock firmware is licensed to the device. Keep the backup outside the repo.

1. Identify the port and check the chip (`pio device list`, then
   `esptool --port <port> chip-id` or `flash-id`). Expect ESP32-D0WD-V3 and a
   4 MB flash. Close any serial monitor.
2. Read the whole flash. Use 460800 baud: 921600 dropped bytes on the CH340
   during our backup.

   ```sh
   esptool --port <port> -b 460800 read-flash 0x0 0x400000 nmtv_stock_full.bin
   sha256sum nmtv_stock_full.bin     # record this hash next to the file
   ```

3. Check that the file is 4,194,304 bytes (0x400000) and keep it outside the
   repository, on a second medium if you can.

To return the device to what it was, write the full image back. This puts back
everything that was read, including the stock firmware:

```sh
esptool --port <port> write-flash 0x0 nmtv_stock_full.bin
```

Do not erase flash. Do not flash the `nmtv` or `nmtv-clock` env until a
backup exists and its hash is recorded. The `nmtv` row has `installer: false`,
so the web installer does not offer this board.

## 5. Build and flash the template

```sh
.venv/bin/pio run -e nmtv               # the default app
.venv/bin/pio run -e nmtv-clock         # the desk-clock example
.venv/bin/pio run -e nmtv-clock -t upload
```

Unlike the X4, a normal `-t upload` is the expected way to flash this board. It
also writes the bootloader and partition table, which replaces the stock
layout. The backup in section 4 is what makes that reversible. Identify the
port first and close serial monitors.

## 6. Not verified on hardware

Everything below is pending until a person has run the firmware on their unit
and recorded the result in [TODO.md](../../TODO.md#nm-tv-154):

- Panel colours, orientation, inversion and BGR order (`panel.invert`,
  `panel.bgr`, `panel.rotation`).
- Backlight and panel-power polarity (IO19 and IO21, both active low).
- Panel SPI clock (40 MHz).
- Touch pad on IO32: raw reading, baseline, press, release, double and long
  press.
- The `nmtv-clock` screens and the WiFi, NTP and weather features that depend
  on them.
- Any use of net `VN` (IO39).
- Battery life: no claim is made and none can be made, because there is no
  battery.

Compiling is the only thing checked for `nmtv` and `nmtv-clock`. A simulated
screen is not a display result.

## 7. Sources

- Vendor article with the User_Setup and schematic images:
  <https://www.nmminer.com/2026/03/02/how-to-develop-nm-tv-custom-firmware/>
- Pins, panel and touch values in this file are from the schematic in that
  article. Compare them with a board in hand before relying on them.
