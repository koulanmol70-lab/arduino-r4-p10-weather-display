# Real-Time Weather & Air-Quality Display

> An Arduino UNO R4 WiFi reads temperature, humidity and gas level, and shows them on a **64×32 red LED matrix built from four P10 (HUB12) panels**. The panel driver is written from scratch because the usual library does not run on the UNO R4.

![Arduino](https://img.shields.io/badge/Arduino-UNO%20R4%20WiFi-00979D?logo=arduino&logoColor=white)
![Language](https://img.shields.io/badge/language-C%2B%2B%20(Arduino)-blue)
![Display](https://img.shields.io/badge/display-P10%20HUB12%2064x32-red)
![License](https://img.shields.io/badge/license-MIT-green)

![Demo](docs/images/demo.jpg)

---

## Why this project

A small OLED weather monitor is easy to build. I wanted to see the readings from across a room, so I moved the output to large P10 LED panels. That turned a simple sensor project into a real embedded-systems problem:

- The popular P10 library (DMD2) depends on AVR hardware and **does not work on the Arduino UNO R4** (Renesas RA4M1).
- So I wrote **my own HUB12 driver**: a 1-bit framebuffer, a 5×7 font renderer, and a scanning routine that uses hardware SPI.
- I also had to debug real hardware: wrong connector, unknown signal polarity, swapped panel order and a hand-made power connector.

## Features

- Live **temperature**, **humidity** and **gas / air-quality level** on a 64×32 display (2 panels wide, 2 panels high)
- **Custom HUB12 driver** for the UNO R4: framebuffer, font engine and 1/4-scan refresh
- **Hardware SPI** output (D11 = data, D13 = clock) for stable, flicker-free refresh
- **Sensor smoothing**: 8-sample ADC averaging plus a moving average, and the last valid DHT reading is kept if one read fails
- **Configurable layout**: 1 panel, 2 panels or 2×2, set by two `#define` lines
- Built-in **diagnostic sketches** that find the correct signal polarity and panel order without an oscilloscope

## What it looks like

```
┌─────────────────────┐
│        T:28C        │   temperature
│        H:70%        │   relative humidity
│       AQI:127       │   gas level (relative, see note)
│        GOOD         │   status: GOOD / OK / BAD
└─────────────────────┘
        64 × 32 px (2 × 2 panels)
```

> **Note on "AQI":** the MQ-2 is a broad-range gas sensor. The number shown is a *relative gas-level index* made from the raw 10-bit ADC value (0 to 1023). It is **not** a calibrated, standards-based AQI. See [Limitations](#limitations).

## Build gallery

| | |
|---|---|
| ![Live display](docs/images/final-display-live.jpg)<br>**Live:** the finished 2×2 display running on real sensor data | ![Straightened view](docs/images/demo.jpg)<br>**Straightened view:** T, H, AQI and status, four centred lines |
| ![Rear assembly](docs/images/rear-assembly.jpg)<br>**Rear assembly:** four panels bolted together with nylon standoffs |
| ![Breadboard](docs/images/wiring-breadboard.jpg)<br>**Controller:** UNO R4 WiFi, DHT11 and MQ-2 on a breadboard | ![Panel wiring](docs/images/wiring-panels.jpg)<br>**Panel wiring:** HUB12 ribbon (IN to OUT chain) and power leads |
| ![SMPS](docs/images/smps-wiring.jpg)<br>**Power:** 5 V 20 A SMPS feeding the panels (set to about 5.1 V) | |

**Tested configurations:** 1 panel, 2 panels (2×1) and 2×2.

## Hardware

| Part | Qty | Purpose |
|---|---|---|
| Arduino UNO R4 WiFi | 1 | Microcontroller (Renesas RA4M1, 48 MHz) |
| P10 module, 32×16, red, HUB12 | 4 | LED matrix (4 × 512 LEDs = 2048 LEDs) |
| DHT11 | 1 | Temperature and humidity |
| MQ-2 gas sensor | 1 | Smoke, LPG and combustible gas level |
| 5 V 20 A SMPS | 1 | Power for the LED panels |
| 16-pin IDC ribbon cable and jumper wires | few | Signal link between Arduino and panels |
| 4-pin crimp connectors, terminal block, thick wire | few | Panel power distribution |
| Nylon standoffs and a base board | few | Mounting the panels |

### System overview

```mermaid
flowchart LR
    DHT["DHT11<br/>temp + humidity"] -->|D2| MCU["Arduino UNO R4 WiFi"]
    MQ["MQ-2<br/>gas level"] -->|A0| MCU
    MCU -->|"SPI + control<br/>D6 D7 D8 D9 D11 D13"| P1["P10 #1"]
    P1 --> P2["P10 #2"] --> P3["P10 #3"] --> P4["P10 #4"]
    PSU["5 V 20 A SMPS"] --> P1
    PSU --> P2
    PSU --> P3
    PSU --> P4
```

### Pin map

| Signal | Arduino pin | Notes |
|---|---|---|
| DHT11 data | D2 | |
| MQ-2 analog out | A0 | 10-bit ADC |
| HUB12 OE | D9 | Output enable |
| HUB12 A | D6 | Row select bit 0 |
| HUB12 B | D7 | Row select bit 1 |
| HUB12 SCLK / LAT | D8 | Latch |
| HUB12 CLK | D13 | Hardware SPI SCK |
| HUB12 R / DATA | D11 | Hardware SPI MOSI |
| GND | GND | Shared with the SMPS ground |

Full wiring, power and chaining details are in [`docs/wiring.md`](docs/wiring.md).

## Quick start

1. Wire everything as in [`docs/wiring.md`](docs/wiring.md). **Connect the ribbon to the panel's IN connector.**
2. Install the board package: *Boards Manager → "Arduino UNO R4 Boards"*.
3. Install libraries: *DHT sensor library* (Adafruit) and *Adafruit Unified Sensor*.
4. Open `code/weather_display/weather_display.ino`.
5. Select **Arduino UNO R4 WiFi**, choose the port and upload.
6. Switch on the 5 V supply. The display should show the readings.

### Configuration (top of the sketch)

| Setting | Default | Meaning |
|---|---|---|
| `PANELS_WIDE` / `PANELS_HIGH` | 2 / 2 | Panel grid (1×1, 2×1 and 2×2 are supported) |
| `OE_ON`, `DATA_ON` | `HIGH`, `LOW` | Signal polarity of this panel type |
| `ORDER[4]` | `{1, 0, 3, 2}` | Maps chain position to physical position |
| `USE_HW_SPI` | `1` | Use hardware SPI. Set `0` for the slower bit-bang path |
| `TEST_NUMBERS` | `0` | `1` shows 1 2 3 4 on the panels to check the order |
| `GOOD_BELOW`, `OK_BELOW` | 250, 450 | Gas-level thresholds, calibrate for your sensor |

## How it works (short version)

1. **Framebuffer.** Text is drawn into a 64×32, 1-bit-per-pixel buffer using a 5×7 font.
2. **1/4 scan.** A P10 panel lights 4 of its 16 rows at a time (rows `s, s+4, s+8, s+12`), cycling through `s = 0..3` fast enough that the eye sees a full image.
3. **Shift and latch.** For each scan step the code shifts 128 bits per panel (farthest panel first), pulls the latch, selects the row pair with A and B, and enables the output.
4. **Sensors.** The DHT11 and MQ-2 are read every 3 s. The display output is switched off during the DHT read because the read blocks for about 25 ms.

The full explanation is in [`docs/theory.md`](docs/theory.md).

## Problems I solved

| Problem | Cause | Fix |
|---|---|---|
| `platform arduino:renesas_uno not found` | UNO R4 board package missing | Install *Arduino UNO R4 Boards* |
| Library does not run | DMD2 is AVR-specific | Wrote a custom HUB12 driver |
| Panel stayed blank | Cable was on the **OUT** connector | Moved it to **IN** |
| Unknown signal polarity | Panels differ in OE and data polarity | Diagnostic sketch cycles all 4 combinations |
| Serial Monitor showed garbage | Baud rate mismatch (9600 vs 115200) | Set the monitor to 115200 |
| Left and right halves swapped | Panels chained right to left | `ORDER` array and a numbered test mode |
| No panel power connector | Missing cable | Crimped my own 4-pin power connectors and verified them with a multimeter |

![Halves swapped](docs/images/debug-halves-swapped.jpg)
*Debug photo: left and right halves swapped, fixed with the `ORDER` array.*

More detail is in [`docs/troubleshooting.md`](docs/troubleshooting.md).

## Limitations

- **The "AQI" is not a real AQI.** The MQ-2 responds to many gases, is not calibrated and drifts with temperature and humidity. Treat the number as a relative gas level.
- The DHT11 is a low-cost sensor (about ±2 °C and ±5 % RH).
- The display is refreshed from `loop()`, so the DHT read causes a short blank every 3 seconds.
- No enclosure yet. The mains-powered SMPS needs proper insulation before any permanent use.

## Roadmap

- [ ] Move the display refresh to a hardware timer interrupt so sensor reads never blank the display
- [ ] Brightness control by PWM on the OE pin, with an LDR for automatic brightness
- [ ] Add a particulate sensor (PMS5003) and compute a standards-based AQI
- [ ] Use the UNO R4 WiFi to publish readings (MQTT or a web dashboard) and log data
- [ ] Add scrolling text, clock and an enclosure

## Repository structure

```
.
├── README.md
├── LICENSE
├── code/
│   ├── weather_display/            main firmware
│   └── tests/
│       ├── p10_diagnostic/        finds signal polarity (UNO R4)
│       └── p10_uno_dmd2_test/     known-good test (UNO R3 + DMD2)
└── docs/
    ├── wiring.md
    ├── theory.md
    ├── troubleshooting.md
    └── images/
```

## Safety

The 5 V supply is powered from **220 V mains**. Wire the mains side only when the supply is unplugged, keep the terminals covered, use a fused plug with earth, and keep the supply away from fabric and from the panels. If you are unsure, ask a qualified electrician.

## License

MIT, see [`LICENSE`](LICENSE).

## Author

**Anmol Koul**, [GitHub](https://github.com/koulanmol70-lab)
