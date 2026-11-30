# MPDIGI Hardware

This directory contains the electrical design, wiring documentation, PCB files, and bill of materials for MPDIGI.

## Hardware Architecture

MPDIGI is built around an **ESP32-CAM** for camera, storage, audio, display, and wireless functions, with an **Arduino Pro Mini** dedicated to the physical controls.

The Pro Mini sends button and rotary-encoder events to the ESP32-CAM over I2C.

## Main Components

| Component | Purpose |
| --- | --- |
| ESP32-CAM AI-Thinker | Main controller, Wi-Fi, camera interface, microSD storage |
| OV2640 camera | Photo capture and live preview source |
| Arduino Pro Mini | Button and rotary encoder controller |
| 0.96-inch 128x64 SSD1306 OLED | Camera preview, menus, music UI, transfer information |
| EC11 rotary encoder | Scrolling, song selection, and volume control |
| Push button - Shutter | Captures a photo |
| Push button - Mode | Switches Camera/Music modes; long hold enters Wireless Transfer |
| Encoder push button | Selects/plays/pauses music |
| Adafruit TLV320DAC3100 | Audio DAC and headphone output |
| microSD card | Stores captured JPEGs and MP3 files |
| 3.7 V LiPo battery | Portable power source |
| TP4056 USB-C charging module | LiPo charging |
| MT3608 boost converter | 5 V power rail |
| TLV75733PDBVR | 3.3 V regulated power rail |
| Slide switch | Main power control |
| 1 uF capacitors | Regulator input/output decoupling |

## Control Pin Mapping

| Arduino Pro Mini Pin | Function |
| --- | --- |
| D2 | Shutter |
| D3 | Rotary encoder CLK |
| D4 | Rotary encoder DT |
| D5 | Mode |
| D6 | Encoder push / Select Song |
| A4 | I2C SDA |
| A5 | I2C SCL |

## Directory Structure

```text
hardware/
├── README.md
├── wiring/
│   └── README.md
└── pcb/
    └── README.md
```

### wiring/

Electrical schematic and wiring documentation.

Upload the EasyEDA schematic PDF here as:

`hardware/wiring/MPDIGI_SCHEMATIC.pdf`

### pcb/

PCB fabrication and design exports.

Upload the PCB fabrication ZIP here as:

`hardware/pcb/MPDIGI_PCB.zip`

## Bill of Materials

The component table above is a high-level BOM. A detailed BOM can be added later with quantities, exact part numbers, package/footprint, supplier, and notes once the final hardware revision is locked.

## Notes

The hardware documentation reflects the final MPDIGI prototype wiring. Firmware documentation is available in `firmware/README.md`.
