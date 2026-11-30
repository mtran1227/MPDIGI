# MPDIGI Firmware

MPDIGI uses two microcontrollers:

- **ESP32-CAM (AI-Thinker)** — camera, OLED interface, microSD storage, MP3 playback, TLV320DAC3100 audio, and Wi-Fi photo transfer.
- **Arduino Pro Mini** — reads the physical buttons and rotary encoder, then sends control events to the ESP32-CAM over I2C.

## Firmware Layout

```text
firmware/
├── esp32-cam/
│   └── mpdigi_esp32.ino
├── pro-mini/
│   └── mpdigi_controls.ino
└── README.md
```

## Pro Mini Controls

The final control pin mapping is:

| Pro Mini Pin | Control |
| --- | --- |
| D2 | Shutter button |
| D3 | Rotary encoder CLK |
| D4 | Rotary encoder DT |
| D5 | Mode button |
| D6 | Encoder push / Select Song |

The controls use `INPUT_PULLUP`, so button presses pull the corresponding input LOW.

## I2C Communication

The ESP32-CAM is the I2C master and the Pro Mini is an I2C slave at address:

```cpp
#define PRO_MINI_ADDRESS 0x21
```

The Pro Mini stores control actions as event bits. When the ESP32 requests a byte, the Pro Mini returns the pending events.

| Event | Value | Function |
| --- | ---: | --- |
| `SHUTTER_EVENT` | `0x01` | Capture a photo |
| `MODE_EVENT` | `0x02` | Short Mode press |
| `ENCODER_LEFT` | `0x04` | Scroll left / previous / volume down |
| `ENCODER_RIGHT` | `0x08` | Scroll right / next / volume up |
| `SELECT_EVENT` | `0x10` | Select/play/pause |
| `TRANSFER_EVENT` | `0x20` | Long Mode hold |

## Mode Controls

### Short Mode Press

A short press of the Mode button on **D5** switches between:

```text
Camera Mode <-> Music Mode
```

### Long Mode Hold

Holding the Mode button sends `TRANSFER_EVENT` and enters:

```text
Camera / Music
      |
      | long hold
      v
Wireless Transfer Mode
```

The current Pro Mini firmware uses a **1.2 second** long-press threshold.

In Wireless Transfer Mode, the ESP32-CAM creates the local Wi-Fi access point:

- **Network:** `DigiCam`
- **Password:** `digicam123`
- Open the IP address shown on the OLED (normally `192.168.4.1`) to view and download photos.

A short Mode press exits Wireless Transfer Mode and returns to Camera Mode.

## Camera Mode

- OLED displays the live camera preview.
- Press **Shutter (D2)** to capture a full-resolution JPEG.
- Photos are saved to the ESP32-CAM microSD card as `pic_XXXX.jpg`.
- Music can continue playing in the background while Camera Mode is active.

## Music Mode

- Rotate the encoder on **D3/D4** to browse songs when music is stopped or paused.
- Press **Select (D6)** to play, pause, or resume.
- While a song is playing, rotating the encoder adjusts volume.
- MP3 files are read from the microSD card.
- Audio is output through the TLV320DAC3100 over I2S.

## ESP32-CAM Responsibilities

The ESP32 firmware handles:

- OV2640 camera initialization and live OLED preview
- Full-resolution JPEG capture
- microSD photo storage
- MP3 file loading and playback
- TLV320DAC3100 configuration
- I2S audio output
- Pro Mini control polling over I2C
- Camera, Music, and Wireless Transfer modes
- Wi-Fi access point and local photo-download web server

## Required Libraries

The ESP32 firmware uses:

- Adafruit GFX Library
- Adafruit SSD1306
- Adafruit TLV320DAC3100
- ESP8266Audio MP3 classes (`AudioGeneratorMP3`, `AudioFileSourceFS`, `AudioOutput`)
- ESP32 Camera
- WiFi / WebServer
- SD_MMC
- Wire

The Pro Mini firmware uses the standard Arduino `Wire` library.
