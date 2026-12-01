# MPDIGI Troubleshooting Log

This document records important debugging episodes from MPDIGI development. Historical problems are kept here even when later revisions changed the architecture.

## 1. ESP32-CAM GPIO Pressure

**Problem:** Camera, microSD, OLED, audio, buttons, and an encoder competed for a small number of usable ESP32-CAM pins.

**Investigation:** The camera already consumes many fixed GPIOs. microSD also consumes GPIO unless configured carefully.

**Decision / fix:**
- Use SD_MMC in 1-bit mode.
- Move buttons and the rotary encoder to an Arduino Pro Mini.
- Send control events to the ESP32-CAM over I2C.

**Lesson:** On highly integrated embedded boards, pin allocation has to be treated as a system-level resource.

---

## 2. OLED + Pro Mini Worked on Breadboard but Not Perfboard

**Symptoms:** The OLED and Pro Mini worked during breadboard testing but did not behave correctly after the circuit was transferred to perfboard.

**Investigation:** Because the same functional blocks had already worked before soldering, the perfboard wiring/solder implementation became the primary suspect rather than immediately rewriting firmware.

**Outcome:** The issue reinforced the need to validate continuity, power, ground, and signal routing after each physical integration step.

**Lesson:** Preserve a known-good breadboard baseline and move subsystems incrementally.

---

## 3. TLV320 DAC Bring-Up

**Symptoms / checks:** The audio DAC needed to be verified independently before full MP3 playback was integrated.

**Confirmed result:** The TLV320DAC3100 responded at I2C address `0x18`.

**Integration detail:** A tone-test/library configuration required the symbolic `TLV320DAC3100_DATA_LEN_16` setting instead of passing a raw numeric `16`.

**Final audio signals used in the integrated design:**
- BCLK: GPIO4
- WSEL/LRCLK: GPIO12
- DIN: GPIO1

**Constraint:** Using GPIO1 for audio data means normal serial usage is constrained while that pin is serving the audio interface.

**Lesson:** Bring up a complex peripheral in stages: I2C detection, configuration, simple output, then full media decoding.

---

## 4. GPIO12 / Boot and SD Interaction

**Historical symptom:** During audio integration, GPIO12/WSEL could interfere with reliable boot behavior.

**Mitigation explored:** A 10 kOhm pulldown was used during testing.

**Related constraint:** GPIO2 was kept reserved for the built-in SD interface, and 1-bit SD mode reduced the number of SD pins needed.

**Lesson:** ESP32 strapping pins and board-specific peripheral wiring must be considered before assigning audio/control signals.

---

## 5. Early Combined Music + Camera Problems

**Symptoms observed in an earlier combined revision:**
- volume control worked
- pause/play could require two button presses
- switching back to the camera could produce a camera error

**Investigation / design response:** The combined firmware was reorganized so controls are serviced promptly and the audio playback state is not identical to the visible UI state.

**Final design principle:** Camera UI and background audio can coexist. Music Mode is primarily the dedicated music-control interface.

**Lesson:** A UI state machine and a long-running media process should not automatically be modeled as mutually exclusive states.

---

## 6. Camera + Music Resource Coordination

**Problem:** Camera preview/capture and MP3 decoding both require continuous ESP32 work.

**Firmware logic:**
- process user controls before MP3 decoding
- continue servicing the MP3 decoder while Camera UI is active
- reduce/coordinate camera preview work during playback
- manage audio around higher-cost camera capture operations

**Result:** Music can continue in the background while the user is in the Camera UI.

**Lesson:** Cooperative scheduling can support apparently simultaneous embedded features without treating each feature as a separate hardware processor.

---

## 7. Wireless Transfer Resource Switching

**Problem:** Wi-Fi transfer, camera preview, SD access, and audio all share ESP32 resources.

**Implementation:** Wireless Transfer is entered intentionally through a long Mode hold. The firmware changes camera/Wi-Fi state for transfer and restores the normal interface when leaving the transfer state.

**Confirmed capability:** The ESP32 creates a `DigiCam` access point and exposes stored photos through a local browser page, normally at `192.168.4.1`.

**Historical feature difference:** Clear SD existed in an older web-transfer implementation but is not part of the current final firmware.

**Lesson:** Documentation must follow the final integrated revision, not every feature that existed in an earlier prototype.

---

## 8. Pro Mini Pin-Mapping Drift

**Problem:** Multiple control mappings appeared during development, and a reconstructed sketch initially did not match the physical final mapping.

**Final mapping:**
- D2 — shutter
- D3 — encoder CLK
- D4 — encoder DT
- D5 — mode
- D6 — encoder push/select

**Fix:** Firmware documentation and the repository were corrected to use the final mapping consistently.

**Lesson:** Keep one authoritative pin map beside the schematic and update it whenever wiring changes.

---

## 9. Power-System Debugging

**Problem:** Portable power went through several design and troubleshooting discussions as the prototype evolved.

**Components involved:**
- 3.7 V LiPo
- TP4056 charger/protection
- MT3608 boost converter
- regulated 3.3 V rail
- power switch

**Debugging method:** Verify each stage separately:
1. battery voltage
2. charger/protection input and output
3. switched rail
4. regulator/boost output
5. voltage under load
6. only then debug downstream firmware/peripherals

**Historical note:** Earlier conversations considered more than one rail architecture. Those proposals are intentionally not presented here as a single confirmed final circuit.

**Lesson:** A valid no-load regulator voltage does not by itself prove the complete power system will operate correctly under ESP32-CAM load.

---

## 10. Enclosure Fit and Retention

**Problem:** The enclosure had to fit a real stacked prototype with headers, wiring, ports, camera, and display rather than idealized board dimensions.

**Iterations / fixes:**
- stack the boards back-to-back
- add internal board-retention grooves
- avoid screws where possible
- use a removable end/top concept
- provide camera, OLED, USB-C, and headphone openings
- increase internal clearance where headers/wiring required it

**Lesson:** Mechanical CAD should be driven by measured assembled hardware, not only nominal module dimensions.

---

# General Debugging Strategy Learned

MPDIGI repeatedly benefited from the same sequence:

```text
Reproduce problem
      |
      v
Isolate subsystem
      |
      v
Measure / verify hardware
      |
      v
Test simplest firmware case
      |
      v
Integrate one feature
      |
      v
Retest full system
```

The largest integration problems appeared when individually working subsystems began sharing pins, buses, power, timing, or physical space.
