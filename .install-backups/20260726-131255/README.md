# NBD106

G106-specific touchscreen controller firmware for the standard ESP32-2432S028R "Cheap Yellow Display" (CYD).

## Current bootstrap

- Native 240x320 portrait UI
- v003 startup display diagnostic: rotations 0,1,2,3 shown for 1.3 s each
- LCD forced to HSPI; touch controller uses its separate CYD VSPI wiring
- Theme/style tokens from the first commit
- Default NBD Amber theme: rich amber on black; red reserved for errors
- G106-specific mode set: LSB, USB, LSB-D, USB-D, AM, CW
- Fake operating state for UI development
- Frequency keypad
- Memory list and detail view
  - single tap: inspect after the double-tap window
  - double tap: load immediately
- Audio convenience page
- Settings shell
- About page
- Direct XPT2046 touch driver; no external touch-library API dependency
- G106 UART initialized at 19200 8N1 on CYD P3 GPIO35 RX / GPIO22 TX
- No G106 polling or commands yet

## Commands

Build:

    ./tools/build.sh

Find stable serial IDs:

    ./tools/ports.sh

Upload (auto-detects a single CH340-family CYD):

    ./tools/upload.sh

Monitor:

    ./tools/monitor.sh

If more than one CH340-family device is attached, pass the stable `/dev/serial/by-id/...` path as the first argument to upload.sh or monitor.sh.

## v003 diagnostic

- Explicit TFT RGB order correction for the blue-for-amber symptom
- Startup rotation sweep 0 -> 1 -> 2 -> 3
- Full-screen clear on every diagnostic frame
- Serial reports width/height for every rotation
- Final UI still lands on rotation 0 until the correct physical orientation is confirmed
