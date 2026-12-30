# Troubleshooting

## Build and upload

| Symptom | Cause | Fix |
|---|---|---|
| `Platform 'arduino:renesas_uno' not found` | Board package not installed | *Boards Manager → Arduino UNO R4 Boards → Install*, then restart the IDE |
| Upload fails | Charge-only USB cable or wrong port | Use a data cable and re-select the port |
| Serial Monitor shows garbage | Baud rate mismatch | Select **115200** in the Serial Monitor |

## Display

| Symptom | Cause | Fix |
|---|---|---|
| Completely blank | Ribbon on the **OUT** connector | Move it to the **IN** connector (the one marked `OE` / `GND`) |
| Completely blank | Wrong signal polarity | Run `p10_diagnostic`. It cycles 4 polarity combinations every 5 s. Set `OE_ON` and `DATA_ON` to the combination that lights the panel |
| Completely blank | Wrong wire in the wrong header hole | Re-find pin 1 and re-check the pin table |
| Random pixels or noise | Loose jumper (CLK, LAT or DATA) | Reseat the jumpers and keep them short |
| Text cut in the middle, halves swapped | Panel chain order differs from the screen layout | Set `TEST_NUMBERS 1`, see where 1 2 3 4 appear and change `ORDER[]` |
| Flicker | Slow bit-banged output | Set `USE_HW_SPI 1` |
| Only one panel works | Missing power or ribbon on the next panel | Check the power socket contacts and the OUT → IN cable |

## Power

| Symptom | Fix |
|---|---|
| Voltmeter shows -5 V | Probes are reversed |
| Panel dead, wires read 5 V | The crimped connector does not touch the pins. Measure at the panel capacitor or the pin tails |
| SMPS stays cold | Normal at low load. A cold supply does not mean a fault |

## Sensors

| Symptom | Fix |
|---|---|
| `T:--` | DHT11 data wire (D2) or a missing pull-up on a bare 4-pin DHT11 (use 10 kΩ between DATA and VCC) |
| Gas value always high or 1023 | MQ-2 still warming up, or the wrong pin (use AO, not DO) |

## Finding the panel order

`TEST_NUMBERS 1` draws a number in each logical screen position:

```
1 2
3 4
```

If the numbers appear in different places, the chain is cabled differently. Note which physical panel shows which number and update `ORDER[]`. In this build the chain runs right to left on both rows, which gives `ORDER = {1, 0, 3, 2}`.
