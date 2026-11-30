# MPDIGI Wiring and Schematic

This directory contains the final electrical schematic for MPDIGI.

## Schematic

[`MPDIGI_SCHEMATIC.pdf`](./MPDIGI_SCHEMATIC.pdf)

The EasyEDA schematic documents the electrical connections between the major MPDIGI subsystems:

- ESP32-CAM AI-Thinker
- Arduino Pro Mini
- 0.96-inch SSD1306 OLED
- shutter and mode buttons
- EC11 rotary encoder / select switch
- Adafruit TLV320DAC3100 audio section
- battery charging and power circuitry
- 3.3 V regulation

## Pro Mini Controls

| Pin | Function |
| --- | --- |
| D2 | Shutter |
| D3 | Rotary encoder CLK |
| D4 | Rotary encoder DT |
| D5 | Mode |
| D6 | Encoder push / Select Song |
| A4 | I2C SDA |
| A5 | I2C SCL |

For the full component overview, see `../README.md`. PCB fabrication outputs are stored in `../pcb/`.
