# MPDIGI System Testing

This page separates tests supported by the development record from checks that should be repeated on the final assembled revision.

## Confirmed During Development

| Subsystem / Test | Observed Result | Status |
| --- | --- | --- |
| OV2640 camera initialization | Camera baseline operated | Confirmed |
| OLED preview | Live camera preview displayed | Confirmed |
| Photo capture | JPEG capture worked | Confirmed |
| microSD storage | Images saved with sequential filenames | Confirmed |
| TLV320 I2C detection | DAC responded at `0x18` | Confirmed |
| Volume control during audio integration | Volume adjustment worked | Confirmed during integration |
| Wi-Fi access point | `DigiCam` AP / local transfer interface operated | Confirmed |
| Photo download | Stored photos exposed through local web interface | Confirmed |
| Camera UI + background music | Integrated firmware supports continued playback while Camera UI is active | Final integrated behavior |
| Pro Mini control architecture | Controls sent to ESP32-CAM over I2C | Final integrated design |

## Historical Issues to Regression-Test

| Test | Why |
| --- | --- |
| Play/pause requires only one press | Earlier revision sometimes required two presses |
| Music → Camera transition | Earlier combined revision could produce a camera error |
| Cold boot with audio hardware attached | GPIO12/WSEL caused boot concerns during integration |
| Perfboard I2C/control continuity | Breadboard worked while one perfboard revision did not |
| Wireless Transfer enter/exit | Requires camera/Wi-Fi resource switching |
| Photo capture while music is playing | Exercises camera/audio resource coordination |

## Final Hardware Acceptance Checklist

These are useful checks for the final assembled device. Mark them after testing the exact final hardware revision.

- [ ] Device powers on reliably from the battery.
- [ ] OLED initializes and displays the interface.
- [ ] Camera preview appears.
- [ ] D2 shutter captures exactly one photo per press.
- [ ] Captured JPEG is readable from microSD.
- [ ] D3/D4 encoder direction matches the UI.
- [ ] D6 selects / controls music as intended.
- [ ] Short D5 press switches Camera/Music UI.
- [ ] Long D5 hold enters Wireless Transfer.
- [ ] MP3 playback starts successfully.
- [ ] Volume adjustment works.
- [ ] Music continues while Camera UI is active.
- [ ] Photo capture succeeds while music has been playing.
- [ ] Wireless AP appears on a phone/laptop.
- [ ] Browser can open the transfer page.
- [ ] JPEG can be downloaded.
- [ ] Leaving Wireless Transfer restores normal operation.
- [ ] Headphone output is clean at normal listening volume.
- [ ] No brownout/reset occurs during camera capture, audio, or Wi-Fi activity.
- [ ] Enclosure buttons/encoder operate without binding.
- [ ] USB-C charging port and headphone jack remain accessible.

## Suggested Evidence

For portfolio documentation, attach evidence rather than only marking a test as passed:

- photo of the OLED camera preview
- example captured JPEG
- photo/video of encoder and button interaction
- screenshot of the Wi-Fi transfer page
- short video showing music continuing while returning to Camera UI
- photo of the assembled PCB/perfboard stack
- multimeter measurement for final power rails
- final enclosure photos
