# MPDIGI Development Timeline

## 1. Camera, OLED, and Storage Baseline

### Goal
Establish a working digital-camera core before integrating the rest of the device.

### Implementation
- ESP32-CAM AI-Thinker
- OV2640 camera
- 0.96-inch SSD1306 OLED
- microSD storage
- physical shutter input

### Confirmed result
A working baseline was reached with:
- OLED on GPIO13 (SDA) and GPIO3 (SCL)
- microSD using 1-bit SD_MMC mode
- camera preview on the OLED
- JPEG capture to microSD
- sequential filenames such as `pic_0001.jpg`

Using 1-bit SD mode was important because the ESP32-CAM has very limited free GPIO.

### Engineering consequence
The number of peripherals planned for MPDIGI exceeded the comfortably available ESP32-CAM control pins. This became one of the reasons to move the physical user controls to a second microcontroller.

---

## 2. Moving User Controls to an Arduino Pro Mini

### Goal
Add shutter, mode, scrolling, and selection controls without consuming additional ESP32-CAM GPIO.

### Design decision
An Arduino Pro Mini became a dedicated input controller. It reads the buttons and rotary encoder and sends compact control events to the ESP32-CAM over I2C.

### Final control mapping

| Pro Mini Pin | Function |
| --- | --- |
| D2 | Shutter |
| D3 | Encoder CLK |
| D4 | Encoder DT |
| D5 | Mode |
| D6 | Encoder push / Select |
| A4 | I2C SDA |
| A5 | I2C SCL |

The Pro Mini uses I2C address `0x21`.

### Event protocol

| Event | Value |
| --- | --- |
| Shutter | `0x01` |
| Mode | `0x02` |
| Encoder left | `0x04` |
| Encoder right | `0x08` |
| Select | `0x10` |
| Wireless Transfer | `0x20` |

A short Mode press switches the Camera/Music interface. A long Mode hold requests Wireless Transfer.

### Development note
The control pin mapping changed during development and an earlier reconstructed sketch did not match the final wiring. The final mapping above is the mapping used in the current project documentation.

---

## 3. Audio Integration

### Goal
Turn the camera into a combined camera and portable music player.

### Hardware
- Adafruit TLV320DAC3100
- microSD MP3 storage
- 3.5 mm headphone output

### Confirmed integration
During hardware testing, the DAC responded on I2C address `0x18`. The integrated design used:
- BCLK: GPIO4
- WSEL/LRCLK: GPIO12
- audio data: GPIO1
- DAC control over the shared I2C bus

GPIO2 remained reserved for the ESP32-CAM SD interface.

### Firmware pipeline

```text
MP3 on microSD
      |
      v
ESP8266Audio decoder
      |
      v
PCM audio samples
      |
      v
ESP32 I2S
      |
      v
TLV320DAC3100
      |
      v
Headphones
```

One audio-library integration issue required using the library's `TLV320DAC3100_DATA_LEN_16` value rather than a raw numeric `16` for the DAC data-length configuration.

### Historical integration issues
During an earlier combined build:
- volume control worked
- play/pause could require two clicks
- returning to the camera could produce a camera error

These were integration-stage symptoms rather than the intended final behavior and motivated further restructuring of the combined firmware.

---

## 4. Camera UI with Background Music

### Goal
Allow the user to return to the camera without unnecessarily ending music playback.

### Design decision
The final firmware separates the **active UI state** from the **audio playback state**.

Music Mode is the dedicated interface for browsing songs, play/pause, and volume control. Music playback itself can continue while the Camera UI is active.

```text
              ESP32-CAM
                  |
        +---------+---------+
        |                   |
        v                   v
 Active UI State       Audio Service
        |                   |
   Camera/Music         MP3 decode
        |                   |
        +------ concurrent--+
```

The firmware services controls before MP3 decoding so user input such as Select/Pause receives priority. Camera preview can continue while music is playing, with preview work scheduled less aggressively during playback.

Photo capture requires tighter coordination of the shared ESP32 resources; the firmware can temporarily manage audio around capture and then continue playback.

---

## 5. Wireless Photo Transfer

### Goal
Transfer photos without removing the microSD card.

### Implementation
The ESP32-CAM creates its own Wi-Fi access point and serves a local web interface.

- SSID: `DigiCam`
- local page: typically `192.168.4.1`
- photos can be listed and downloaded from the browser

Wireless Transfer is entered with a long Mode-button hold rather than requiring another dedicated external button.

### Resource management
The transfer state requires different ESP32 resources than normal camera preview. The integrated firmware manages camera/Wi-Fi state when entering and leaving transfer mode.

### Historical note
An older firmware revision included a Clear SD web action. The current final firmware should not be documented as supporting that feature unless it is reintroduced.

---

## 6. Breadboard to Perfboard

### Goal
Move from subsystem experiments to a compact physical prototype.

### Development
The camera, OLED, controls, and audio hardware were first verified as separate or breadboarded subsystems before being consolidated.

A significant integration lesson occurred when the OLED and Pro Mini worked on the breadboard but did not behave correctly after being transferred to perfboard. This shifted debugging attention from firmware to the physical wiring/soldered implementation.

### Mechanical/electrical layout
The prototype evolved toward two perfboards arranged back-to-back, with components facing outward and wiring/power hardware between the boards.

This arrangement influenced the enclosure dimensions and later PCB/mechanical decisions.

---

## 7. Power-System Development

### Goal
Power the complete portable device from a rechargeable LiPo battery.

### Architecture explored during development
The project considered multiple supply arrangements while the required rails and modules were still changing. The final project documentation uses a LiPo charging/protection stage, switched power, and regulated rails for the electronics.

Major power components included:
- 3.7 V LiPo
- TP4056 USB-C charger/protection module
- slide power switch
- MT3608 boost converter
- 3.3 V regulation

### Engineering lesson
Power debugging was treated as a staged problem: battery, charger/protection output, regulator/boost output, and load should be verified independently before debugging firmware.

Because several power architectures were discussed during development, earlier proposed rail arrangements should not be treated as evidence of the final PCB implementation.

---

## 8. PCB Design

### Goal
Capture the increasingly complex prototype wiring as a reproducible electrical design.

### Result
The design was moved into EasyEDA and documented with:
- final schematic PDF
- top and bottom copper Gerbers
- solder-mask layers
- paste-mask layers
- silkscreen layers
- board outline
- plated/non-plated drill files
- drill drawing
- fabrication/documentation layer
- flying-probe test data

The schematic and fabrication files are stored under `hardware/`.

The PCB stage represents the transition from ad-hoc prototype wiring toward a reproducible hardware implementation.

---

## 9. Mechanical / Enclosure Development

### Goal
Create a compact enclosure around the actual electronics rather than designing the electronics around an arbitrary case.

### Iterations
The enclosure evolved around:
- two boards stacked back-to-back
- board-retention grooves rather than screws
- removable/end-panel concepts
- clearance for headers and internal wiring
- camera opening
- OLED window
- USB-C access
- headphone-jack access

Fusion 360 was used to iterate on wall geometry, slots, offsets, fillets/tapers, body combinations, and component alignment.

### Final CAD organization
The final enclosure is split into:
- `digifront.stl`
- `digitop.stl`
- `digicover.stl`

The documented assembled envelope is approximately **67.5 x 50 x 48.6 mm**.

---

## 10. Final Integrated Architecture

MPDIGI ultimately became a two-microcontroller embedded system:

```text
Buttons + Encoder
       |
       v
Arduino Pro Mini
       |
      I2C
       |
       v
ESP32-CAM
 |     |      |       |
 v     v      v       v
Camera OLED microSD  Audio
                     |
                     v
                 TLV320 DAC

ESP32-CAM --> Wi-Fi AP --> Browser photo download
```

The architecture reflects the main lessons of the development process: conserve ESP32-CAM GPIO, separate input handling from high-load media tasks, coordinate shared resources in firmware, and design the enclosure around the real integrated hardware.
