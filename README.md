# ES3C35P HelloWorld

A minimal PlatformIO/Arduino template for the **LCDwiki ES3C35P** ESP32-S3
3.5-inch touch display.

It renders a centered `Hello World` label with LVGL in landscape orientation,
maps the capacitive touch controller into that orientation, and draws a red
circle at the touch point while the screen is touched.

## Hardware

- ESP32-S3, 16 MB flash, 8 MB PSRAM
- 320×480 ST77922 IPS display, 16-bit RGB565, QSPI
- Integrated capacitive touch controller
- [Board documentation](https://www.lcdwiki.com/3.5inch_ESP32-S3_Display)

## Pinout

### Display

| Function | GPIO |
| --- | ---: |
| LCD reset | EN (shared with ESP32-S3 reset) |
| LCD chip select | 10 |
| LCD clock | 12 |
| LCD D0 | 11 |
| LCD D1 | 13 |
| LCD D2 | 14 |
| LCD D3 | 9 |
| Backlight, active high | 41 |

### Capacitive touch

| Function | GPIO |
| --- | ---: |
| I2C SDA | 38 |
| I2C SCL | 39 |
| Reset | 48 |
| Interrupt | 47 |
| I2C address | `0x55` |

The touch-controller reset should be asserted briefly and then released after
LCD initialization.

### Other board connections

| Function | GPIO |
| --- | ---: |
| RGB LED | 40 |
| SD_CLK | 5 |
| SD_CMD | 4 |
| SD_D0 | 6 |
| SD_D1 | 7 |
| SD_D2 | 2 |
| SD_D3 | 3 |
| Battery voltage ADC | 8 |
| Expansion I/O | 45, 46 |

The RGB LED, SD card, battery, and audio interfaces are not used by this
HelloWorld project.

## Build

This project uses the Arduino-ESP32 backend under PlatformIO.

```sh
pio run
```

The LVGL dependency is included in `platformio.ini`; no separate LVGL project
configuration file is required.

## Flash

The board is configured to use `/dev/ttyACM0`:

```sh
pio run -t upload
```

On first use, hold the BOOT button while connecting or resetting if the native
USB serial device does not enter download mode automatically.

Monitor serial output:

```sh
pio device monitor --port /dev/ttyACM0 --baud 115200
```

Touching the display prints raw and landscape-mapped coordinates to the serial
monitor.

## Template behaviour

- Portrait panel resolution: 320×480
- LVGL logical resolution: 480×320 in landscape
- Display rotation: 90 degrees
- Color format: RGB565
- Full LVGL frames are copied into a physical-panel framebuffer before QSPI transfer
- Touch marker: 40×40 pixel circle, red with a white border

## Files

- `platformio.ini` — PlatformIO environment and dependencies
- `src/main.cpp` — ST77922 initialization, LVGL port, framebuffer mapping, and
  touch marker
