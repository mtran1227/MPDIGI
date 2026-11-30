# MPDIGI 📷🎵

MPDIGI is a custom portable digital camera developed through iterative hardware, software, PCB, and enclosure prototyping. It combines photo capture, music playback, local storage, and wireless photo transfer in a compact 3D-printed device.

![MPDIGI enclosure render](cad/renders/digicam_hero_render.png)

## Features

### 📷 Camera Mode
- Live camera preview on the OLED
- Photo capture with the OV2640 camera
- Full-resolution JPEG images saved to microSD
- Shutter control through the Arduino Pro Mini

### 🎵 Music Mode
- Browse MP3 files stored on microSD
- Audio playback through the TLV320DAC3100
- Rotary encoder song navigation and volume control
- Encoder push button for song selection/playback
- 3.5 mm headphone output

### 📡 Wireless Transfer Mode
- ESP32-CAM creates a local Wi-Fi access point
- Phone or laptop connects directly to MPDIGI
- Transfer page available at the IP shown on the OLED, normally `192.168.4.1`
- Download stored photos without removing the microSD card
- Entered by long-holding the Mode button

## System Overview

The **ESP32-CAM AI-Thinker** is the main controller for camera capture, OLED output, microSD storage, wireless transfer, and audio. An **Arduino Pro Mini** handles the physical controls and communicates events to the ESP32-CAM over I2C.

### Main Hardware
- ESP32-CAM AI-Thinker
- OV2640 camera
- Arduino Pro Mini
- 0.96-inch 128×64 SSD1306 OLED
- microSD storage
- Adafruit TLV320DAC3100 audio DAC
- EC11 rotary encoder
- Shutter and Mode buttons
- 3.7 V LiPo battery
- TP4056 USB-C charging module
- MT3608 boost converter
- TLV75733PDBVR 3.3 V regulator
- Slide power switch
- Custom PCB fabrication files

For the component list, schematic, control mapping, and PCB documentation, see [`hardware/README.md`](hardware/README.md).

## Power Architecture

```text
3.7 V LiPo
    │
    ▼
TP4056 Charging / Protection
    │
    ▼
Power Switch
    │
    ├── MT3608 Boost Converter ──► 5 V ──► ESP32-CAM
    │
    └── 3.3 V Regulator ─────────► 3.3 V electronics
```

All modules share a common ground.

## Controls

| Pro Mini Pin | Control |
| --- | --- |
| D2 | Shutter |
| D3 | Rotary encoder CLK |
| D4 | Rotary encoder DT |
| D5 | Mode |
| D6 | Encoder push / Select Song |

A **short Mode press** switches between Camera and Music modes. A **long Mode hold** enters Wireless Transfer mode.

Full firmware behavior and I2C event definitions are documented in [`firmware/README.md`](firmware/README.md).

## Software Flow

```text
Power On
   │
   ▼
Initialize Hardware
   │
   ├── Camera Mode ◄──► Music Mode
   │       short Mode press
   │
   └── long Mode hold ──► Wireless Transfer Mode
```

## Schematic and PCB

The final electrical schematic is available at:

[`hardware/wiring/MPDIGI_SCHEMATIC.pdf`](hardware/wiring/MPDIGI_SCHEMATIC.pdf)

The [`hardware/pcb/`](hardware/pcb/) directory contains the PCB manufacturing outputs, including:

- top and bottom copper
- top and bottom solder mask
- top and bottom paste mask
- top and bottom silkscreen
- board outline
- plated and non-plated drill files
- drill drawing
- fabrication/documentation layer
- flying-probe test data

See [`hardware/pcb/README.md`](hardware/pcb/README.md) for the layer-by-layer description.

## Prototype Development

MPDIGI was developed through multiple physical iterations rather than as a single final build.

### 1. Breadboard Prototype
The major subsystems were first tested individually, including camera capture, OLED output, microSD storage, controls, audio, and the power system.

### 2. Perfboard Prototype
The electronics were moved from the breadboard to perfboard to create a compact, self-contained assembly. Two perfboards were arranged back-to-back with components facing outward and wiring and power components between them.

### 3. PCB Design
The electrical design was captured in EasyEDA and exported as a complete set of PCB fabrication files. The schematic and manufacturing outputs are stored under `hardware/`.

### 4. Enclosure Development
The enclosure was designed around the physical electronics. Multiple case, groove, retention, and removable-panel concepts were prototyped before the final enclosure.

### 5. Final CAD
The final enclosure is split into three printable parts:

- `digicover.stl`
- `digifront.stl`
- `digitop.stl`

The assembled enclosure is approximately **67.5 × 50 × 48.6 mm**.

## Repository Structure

```text
MPDIGI/
├── README.md
├── .gitignore
├── firmware/
│   ├── README.md
│   ├── esp32-cam/
│   │   └── mpdigi_esp32.ino
│   └── pro-mini/
│       └── mpdigi_controls.ino
├── hardware/
│   ├── README.md
│   ├── wiring/
│   │   ├── README.md
│   │   └── MPDIGI_SCHEMATIC.pdf
│   └── pcb/
│       ├── README.md
│       ├── Gerber_*
│       ├── Drill_*
│       └── FlyingProbeTesting.json
├── cad/
│   ├── stl/
│   └── renders/
├── docs/
└── images/
```

## CAD

Printable enclosure components belong in `cad/stl/`, with enclosure renders in `cad/renders/`.

## Current Status

The project includes working camera preview and capture, microSD storage, OLED interaction, physical controls, MP3/audio integration, wireless photo transfer, electrical schematic documentation, PCB fabrication outputs, and a custom 3D-printed enclosure design.

## Future Improvements

- Refine PCB layout and integration for a smaller electronics stack
- Refine enclosure tolerances around the final hardware
- Improve battery and power management
- Increase wireless transfer speed
- Refine the user interface

---

Designed and built by Mai Tran.
