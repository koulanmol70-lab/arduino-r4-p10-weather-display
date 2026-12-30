# Wiring

> The supply is powered from 220 V mains. Wire everything with the supply **unplugged** and the USB cable removed.

## 1. Sensors

| Sensor pin | Arduino |
|---|---|
| DHT11 VCC / DATA / GND | 5V / D2 / GND |
| MQ-2 VCC / AO / GND | 5V / A0 / GND |

## 2. Arduino to panel 1 (HUB12 input header)

Use the connector marked with `OE` and `GND` on the PCB. **That is the IN connector.** If the cable is on the OUT connector the display stays blank.

| HUB12 pin | Name | Arduino |
|---|---|---|
| 1 | OE | D9 |
| 2 | A | D6 |
| 3 | GND | GND |
| 4 | B | D7 |
| 8 | CLK | D13 |
| 10 | LAT | D8 |
| 12 | R / DATA | D11 |

Pin 1 is the end marked `OE`. On an IDC ribbon, pin 1 is the wire with the coloured stripe.

Finding pin 1 on a header you cannot read: with the supply unplugged, put one multimeter probe on the supply GND and touch the header holes with the other. A row of GND holes gives continuity. The hole at the end of that row that does **not** is pin 1 (OE). If your meter beeps on signal pins too, use the 200 Ω resistance range: true GND holes read close to 0 Ω.

## 3. Chaining the panels

```
Arduino -> [P1 IN | OUT] -> [P2 IN | OUT] -> [P3 IN | OUT] -> [P4 IN]
```

Signals only go through the ribbon cables. Power does not.

If a ribbon is too short, join two cables with jumper wires, matching pin 1 to pin 1, pin 2 to pin 2, and so on for pins 1, 2, 3, 4, 8, 10, 12. Keep the jumpers short.

## 4. Power

Each panel has a 4-pin 5 V power socket labelled `VCC` and `GND` on the PCB (two `VCC` pins, two `GND` pins).

```
SMPS +V ----+---- panel 1 VCC (2 pins)
            +---- panel 2 VCC
            +---- panel 3 VCC
            +---- panel 4 VCC

SMPS -V ----+---- panel 1 GND (2 pins)
            +---- panel 2 GND
            +---- panel 3 GND
            +---- panel 4 GND
            +---- Arduino GND (through the HUB12 GND wire)
```

- Set the SMPS to **5.0 to 5.1 V** with a multimeter **before** connecting the panels (use the `+V ADJ` potentiometer).
- Use thick wire from the SMPS to a terminal block and thin crimped wires from the block to each panel socket.
- Power the Arduino from USB. **Do not** power the panels from the Arduino's 5 V pin.
- Check that every power contact reaches the panel: with the supply off, test continuity from each wire end to the matching pin tail. Check there is **no** continuity between VCC and GND.

## 5. Mains side of the SMPS

| Terminal | Wire |
|---|---|
| L | Live (red) |
| N | Neutral (black) |
| Earth | Earth (green) |

Check the 110/220 V selector (if the supply has one) is on **220 V** before powering on. Keep the terminal cover fitted.
