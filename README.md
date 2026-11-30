# MPDIGI 📷🎵

MPDIGI is a custom portable digital camera developed through iterative hardware, software, and enclosure prototyping. It combines photo capture, music playback, local storage, and wireless photo transfer in a compact 3D-printed device.

![MPDIGI enclosure render](cad/renders/digicam_hero_render.png)

## Features

### 📷 Camera Mode
- Live camera preview on the OLED
- Photo capture with the OV2640 camera
- Images saved to microSD

### 🎵 Music Mode
- Browse stored music
- Audio playback through the TLV320DAC3100
- 3.5 mm headphone output

### 📡 Wireless Transfer Mode
- ESP32-CAM creates a local Wi-Fi access point
- Phone or laptop connects directly to MPDIGI
- Transfer page available at `192.168.4.1`
- Download stored photos without removing the microSD card
- Option to clear the SD card after transfer

## System Overview

The ESP32-CAM is the main controller for the camera, display, storage, wireless transfer, and audio functions. An Arduino Pro Mini provides additional GPIO for the physical controls.

### Main Hardware
- ESP32-CAM AI-Thinker
- OV2640 camera
- Arduino Pro Mini
- 0.96-inch OLED display
- microSD storage
- Adafruit TLV320DAC3100 audio DAC
- Physical buttons and scroll control
- 3.7 V 2000 mAh LiPo battery
- TP4056 charging/protection module
- MT3608 boost converter
- 3.3 V linear regulator
- Slide power switch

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
    └── 3.3 V Linear Regulator ──► 3.3 V electronics
```

All modules share a common ground.

## Controls

Physical buttons and the scroll control are read through the Arduino Pro Mini. The Pro Mini communicates the user inputs to the ESP32-CAM, allowing the interface to move between the three operating modes.

## Software Flow

```text
Power On
   │
   ▼
Initialize Hardware
   │
   ▼
Main Menu
   │
   ├── Camera Mode
   ├── Music Mode
   └── Wireless Transfer Mode
```

## Prototype Development

MPDIGI was developed through multiple physical iterations rather than as a single final build.

### 1. Breadboard Prototype
The major subsystems were first tested individually, including camera capture, OLED output, microSD storage, controls, and the power system.

### 2. Perfboard Prototype
The electronics were moved from the breadboard to perfboard to create a compact, self-contained assembly. Two perfboards were arranged back-to-back with components facing outward and wiring and power components between them.

### 3. Enclosure Development
The enclosure was designed around the physical electronics. Multiple case, groove, retention, and removable-panel concepts were prototyped before the final enclosure.

### 4. Final CAD
The final enclosure is split into three printable parts:

- `digicover.stl`
- `digifront.stl`
- `digitop.stl`

The assembled enclosure is approximately **67.5 × 50 × 48.6 mm**.

## Repository Structure

```text
MPDIGI/
├── README.md
├── firmware/
│   ├── esp32-cam/
│   └── pro-mini/
├── hardware/
│   ├── wiring/
│   └── pcb/
├── cad/
│   ├── stl/
│   └── renders/
├── docs/
│   ├── system-overview/
│   ├── prototyping/
│   └── testing/
└── images/
    ├── prototypes/
    └── final/
```

## CAD

Printable enclosure components are in `cad/stl/`, with enclosure renders in `cad/renders/`.

## Current Status

The project includes camera preview and capture, microSD storage, OLED interaction, physical controls, audio hardware integration, wireless transfer functionality, and a custom 3D-printed enclosure.

## Future Improvements

- Consolidate the electronics onto a smaller custom PCB
- Refine enclosure tolerances
- Improve battery and power management
- Increase wireless transfer speed
- Refine the user interface

---

Designed and built by Mai Tran.
