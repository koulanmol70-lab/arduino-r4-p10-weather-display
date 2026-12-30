# Theory

## 1. The P10 LED module

A P10 module is a 32 × 16 grid of LEDs with a 10 mm pitch, so 512 LEDs per panel. A single-colour module has one LED per pixel.

Driving 512 LEDs directly would need 512 outputs. Instead the module uses **multiplexing**:

- The 16 rows are split into 4 groups of 4. This is called **1/4 scan**.
- At any moment only **4 rows** are lit: rows `s`, `s+4`, `s+8`, `s+12` for `s = 0..3`.
- The controller cycles `s = 0, 1, 2, 3` quickly. Because of persistence of vision, the eye sees all 16 rows lit.

Each scan step lights 4 rows × 32 columns = **128 LEDs**, so 128 bits of data are needed per step per panel.

## 2. The HUB12 interface

| Signal | Job |
|---|---|
| `A`, `B` | 2-bit row-group select (which of the 4 scan steps) |
| `CLK` | Shift clock. One data bit enters the shift registers on each clock |
| `DATA` (R) | Serial pixel data |
| `LAT` (SCLK) | Latch. Copies the shifted bits to the LED drivers |
| `OE` | Output enable. Turns the LED outputs on or off |
| `GND` | Ground (many pins) |

Pin order on the 16-pin 2×8 header (odd pins are in one row, even pins in the other):

```
1  OE     2  A
3  GND    4  B
5  GND    6  C   (unused)
7  GND    8  CLK
9  GND   10  LAT
11 GND   12  R / DATA
13 GND   14  G / NC
15 GND   16  D (unused)
```

One scan step on the Arduino:

1. Shift 128 bits (MSB first) per panel with `CLK`.
2. Switch the outputs off with `OE`.
3. Pulse `LAT`.
4. Set `A` and `B` for the next row group.
5. Switch the outputs on with `OE`.

On the panels used here the data is **active low** (a `0` bit lights the LED) and `OE` is **active high**.

## 3. Chaining panels

The panel `OUT` connector is wired to the next panel's `IN` connector. The shift registers of all panels form **one long chain**, so:

- The bits sent **first** end up in the **farthest** panel.
- For 4 panels the firmware sends 512 bits per scan step, farthest panel first.
- The physical position of each panel in the chain depends on how you cable them. The `ORDER[]` array maps chain position to screen position.

## 4. Why a custom driver

The common DMD2 library uses AVR-specific timers and registers. The UNO R4 uses a Renesas RA4M1 (ARM Cortex-M4), so the library does not run. The custom driver only needs `digitalWrite` or hardware SPI, so it is portable.

## 5. Hardware SPI

HUB12 data is clocked MSB first, sampled on the rising edge with the clock idle low, which is **SPI mode 0**. The UNO R4 has `D11 = MOSI` and `D13 = SCK`, so the panel `DATA` and `CLK` lines connect straight to the SPI peripheral. Sending a byte with `SPI.transfer()` replaces 8 slow `digitalWrite` pairs, which gives a fast and stable refresh.

## 6. Sensors

**DHT11.** A digital sensor with a capacitive humidity element and a thermistor. It uses a single-wire protocol and can be read at most once per second. Accuracy is about ±2 °C and ±5 % RH.

**MQ-2.** A metal-oxide semiconductor (SnO₂) gas sensor. A heater warms the element and its resistance falls when reducing gases (LPG, propane, hydrogen, smoke) are present. A voltage divider turns that resistance into an analog voltage, read by the 10-bit ADC (0 to 1023).

Limits of the MQ-2:

- It needs several minutes (ideally longer) to warm up.
- It is **not selective**: it reacts to many gases at once.
- Its output depends on temperature and humidity.
- It is not calibrated, so the value is a **relative** level, not ppm and not an AQI.

## 7. Software structure

```
setup()
  configure pins, SPI, DHT
loop()
  every 3 s:  readSensors()  ->  draw()
  always:     refresh()      (one scan step per call)
```

- `readSensors()` averages 8 ADC samples, smooths them with a moving average, and keeps the last valid DHT value.
- `draw()` clears the framebuffer and renders 4 centred text lines.
- `refresh()` pushes one scan step to the panels.
