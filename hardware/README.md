# MPDIGI Hardware

This directory contains the electrical design, schematic, PCB fabrication files, and hardware documentation for MPDIGI.

## Hardware Architecture

MPDIGI is built around an **ESP32-CAM AI-Thinker** for camera capture, microSD storage, OLED output, audio playback, and Wi-Fi transfer. An **Arduino Pro Mini** handles the physical buttons and rotary encoder and sends control events to the ESP32-CAM over I2C.

## Main Components

| Component | Purpose |
| --- | --- |
| ESP32-CAM AI-Thinker | Main controller, Wi-Fi, camera interface, and microSD storage |
| OV2640 camera | Photo capture and live preview source |
| Arduino Pro Mini | Physical control interface |
| 0.96-inch 128x64 SSD1306 OLED | Camera preview, menus, music UI, and transfer information |
| EC11 rotary encoder | Menu/song scrolling and volume adjustment |
| Shutter push button | Captures a photo |
| Mode push button | Camera/Music switching; long hold enters Wireless Transfer |
| Encoder push button | Song selection and playback control |
| Adafruit TLV320DAC3100 | Audio DAC / headphone output |
| microSD card | Stores JPEG photos and MP3 files |
| 3.7 V LiPo battery | Portable power source |
| TP4056 USB-C charging module | LiPo charging |
| MT3608 boost converter | 5 V power rail |
| TLV75733PDBVR | 3.3 V regulated rail |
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

## Hardware Files

```text
hardware/
├── README.md
├── wiring/
│   ├── README.md
│   └── MPDIGI_SCHEMATIC.pdf
└── pcb/
    ├── README.md
    ├── Gerber_TopLayer.GTL
    ├── Gerber_BottomLayer.GBL
    ├── Gerber_TopSolderMaskLayer.GTS
    ├── Gerber_BottomSolderMaskLayer.GBS
    ├── Gerber_TopPasteMaskLayer.GTP
    ├── Gerber_BottomPasteMaskLayer.GBP
    ├── Gerber_TopSilkscreenLayer.GTO
    ├── Gerber_BottomSilkscreenLayer.GBO
    ├── Gerber_BoardOutlineLayer.GKO
    ├── Gerber_DrillDrawingLayer.GDD
    ├── Gerber_DocumentLayer.GDL
    ├── Drill_PTH_Through.DRL
    ├── Drill_PTH_Through_Via.DRL
    ├── Drill_NPTH_Through.DRL
    └── FlyingProbeTesting.json
```

## Schematic

The final EasyEDA schematic is available in `wiring/MPDIGI_SCHEMATIC.pdf`. It documents the ESP32-CAM, Pro Mini controls, OLED, TLV320DAC3100 audio section, and power circuitry.

## PCB Fabrication Files

The `pcb/` directory contains the exported fabrication files for the MPDIGI PCB, including top/bottom copper, solder mask, paste mask, silkscreen, board outline, drill data, and manufacturing/test information.

See `pcb/README.md` for the layer descriptions.

## Bill of Materials

The component table above serves as a high-level BOM for the prototype. A production BOM can later add quantities, manufacturer part numbers, footprints, suppliers, and sourcing links.

## Firmware

Firmware and software behavior are documented separately in `../firmware/README.md`.
