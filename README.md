# NBD106


<!-- NBD106-LICENSE-NOTICE:BEGIN -->
## License

NBD106 is licensed under the **PolyForm Noncommercial License 1.0.0**.

You may use, study, modify, and share this software for permitted noncommercial purposes. **Commercial use is not permitted.** That includes commercial use of this software, modified versions of it, or products incorporating it, unless you have a separate written commercial license from the copyright holder.

This repository covers the NBD106 software for CYD hardware. It does not publish or license PCB, enclosure, or other hardware-design files.

See [`LICENSE`](LICENSE) for the complete license terms.
<!-- NBD106-LICENSE-NOTICE:END -->

G106-specific touchscreen controller firmware for the standard ESP32-2432S028R "Cheap Yellow Display" (CYD).

## Current bootstrap

- Native 240x320 portrait UI
- LCD forced to HSPI; touch controller uses software SPI on its dedicated CYD pins; built-in microSD owns VSPI
- Flat two-color theme system shared by CYD and web
- Default NBD Amber theme: amber on black; selected controls invert the two colors
- G106-specific mode set: LSB, LSB-D, USB, USB-D, AM, CW
- Radio-confirmed frequency/mode state when CAT replies are available
- Frequency keypad
- Persistent shared memory database on microSD at `/nbd106/memories.json` (versioned JSON schema, stable IDs, no fixed record-count ceiling)
- Memory database uses a retained `/nbd106/memories.bak` recovery copy; an invalid existing database is never silently replaced with defaults
- Memory Manager backed by the shared SD database
  - MEM short press: browse memories
  - MEM long press: store/edit the current frequency (frequency is globally unique)
  - single tap: inspect after the double-tap window
  - double tap: recall immediately
  - edit name, tags, and mode; delete/save locally
  - tag filters use AND semantics; PREV/NEXT walk the filtered working list
  - no banks or channel numbers
  - touchscreen working set is capped at 96 matches; larger results show `MEM LIMIT REACHED - APPLY TAGS` instead of loading a partial list
- Audio convenience page
- Settings shell plus working G106 Connection, Wi-Fi, Sources, and Web Interface pages
- Wi-Fi station scan/picker, saved reconnect, manual AP mode, and reusable onscreen password keyboard
- About page
- Direct XPT2046 touch driver; no external touch-library API dependency
- G106 UART initialized at 19200 8N1 on CYD P3 GPIO35 RX / GPIO22 TX
- Real G106 `0x25` frequency and `0x26` mode/data CAT commands
- Hardware CAT writes OFF at boot until explicitly enabled
- Low-rate automatic frequency/mode synchronization while link is ON
- No live S-meter polling
- Embedded responsive web UI on port 80
  - high-contrast boxed layout that adapts to phone/tablet/desktop widths
  - live frequency/mode/VFO/radio status
  - vertically scrolling SD-backed memory list
  - create/edit/delete memories with the same frequency-unique model as the touchscreen
  - JSON API foundation for later radio/source controls


## Memory storage

Radio memories are stored on the CYD microSD card as:

    /nbd106/memories.json

A blank FAT32 card is sufficient; NBD106 creates the directory and default file automatically. The current schema has no fixed memory-count ceiling. If the SD card is absent or cannot mount, NBD106 still boots with its four factory/default memories in RAM, but edits are not persistent until storage is available.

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

## v004 hardware baseline

Confirmed on the development CYD:
- TFT rotation: 1
- RGB color order correction enabled
- full-screen clear works
- default theme remains NBD Amber
- dim amber token warmed slightly to remove green cast in small tag text
- raw + mapped touch coordinates remain logged for touch calibration
- no G106 CAT commands are sent yet

## v005 geometry correction

The development CYD visually requires TFT rotation 1, but with the previous
native geometry declaration TFT_eSPI exposed a 320x240 logical canvas. The UI
was therefore clipped at y=239.

v005 declares the panel/controller baseline as 320x240. Rotation 1 should now
produce the intended 240x320 logical portrait canvas without changing any UI
layout coordinates.

## v006 ILI9341_2 diagnostic

v005 demonstrated that changing TFT_WIDTH/TFT_HEIGHT does not solve the
ILI9341 rotation canvas. v006 switches to TFT_eSPI's alternative
ILI9341_2_DRIVER and enables panel inversion, then sweeps all four rotations.
The goal is to find a rotation that is both physically upright on this CYD
and exposes a 240x320 logical drawing canvas.

## v007 development CYD baseline

The current development CYD uses:
- `ILI9341_2_DRIVER`
- rotation 2
- inversion enabled
- BGR order for correct NBD Amber rendering

This is intentionally a board-specific configuration. Future production
hardware can get its own direct configuration rather than forcing a generic
display abstraction into NBD106.

## v008 touch calibration

First boot presents four targets in this order:
1. upper-left
2. upper-right
3. lower-right
4. lower-left

Touch and release each target. NBD106 determines raw-axis orientation,
inversion, and usable min/max values, then stores the result in ESP32 NVS.

To repeat calibration later:
Settings -> Touch Calibration

## v009 recovery and calibration behavior

v009 automatically clears the bad calibration produced by v008 one time.
After that, touch calibration is persistent again.

Calibration point acceptance now requires:
1. touch the displayed target
2. release
3. wait briefly for the next target to arm
4. touch the next target

The screen shows `Release... next point` while it is disarmed.

Permanent recovery:
hold the CYD's BOOT button while powering/resetting NBD106. Saved touch
saved calibration is cleared and the built-in CYD baseline is used on the next boot. The calibration wizard remains available from Settings.

Update notes are now consolidated in the top-level `CHANGELOG.md`.

## v010 larger frequency readout

Frequency is the primary visual and interactive object on NBD106. v010
increases the frequency font from TFT_eSPI font 4 to font 6 and gives the
readout additional vertical space. Mode is slightly reduced on the operating
and memory-detail screens so the hierarchy remains frequency first.

This larger target also leaves room for future per-digit tuning interaction.

## v011 frequency typography

The primary frequency readout now uses TFT_eSPI/Adafruit GFX
`FreeMonoBold18pt7b`.

Why:
- built-in font 4 (26 px) was too small
- built-in font 6 (48 px) was too large
- 18 pt FreeMonoBold provides an intermediate heavy readout
- monospaced digits make future per-digit touch tuning easier to align

## v013 digit-switch frequency control

The Operate screen now treats the frequency readout like a bank of classic
radio digit/thumbwheel switches:

    up triangle
       digit
    down triangle

Only numeric columns get arrows; separators do not. Each arrow changes the
local frequency by that digit's decimal place value. A touched column briefly
fills amber with black text for visual press feedback.

The center frequency readout remains a direct-entry target and opens the
numeric keypad.

This is UI-only behavior until G106 CAT control is connected.

## v014 frequency switch bank

The Operate screen now uses a small embedded digit-only bitmap face sized
specifically for the 240-pixel display. `29.999.999` occupies approximately
224 pixels, leaving a narrow margin while retaining the 1 Hz position.

Each digit now sits in a faint rounded switch enclosure with closer up/down
triangles, intentionally evoking classic VHF/UHF digit/thumbwheel controls.
The dim control color is a darker true amber rather than the general dim-text
theme token, because this development panel renders that token with a green cast.

## v015 fixed frequency bank and mode strip

Operate frequency is permanently rendered as:

    00.000.000

so every thumbwheel digit stays in the same physical location when tuning
below 10 MHz.

Directly below the frequency bank is a six-mode selector in the requested
order:

    LSB | LSB-D | USB | USB-D | AM | CW

The active G106 mode is filled amber/black. Other modes remain immediately
visible and selectable with one tap.

## v016 amber cleanup and frequency spacing

All dim/secondary controls in the default NBD Amber theme are now deliberately
warm amber. The development CYD's earlier green/chartreuse rendering is no
longer accepted as a theme color.

The fixed 00.000.000 frequency bank is widened to 236 pixels by increasing
space around the decimal separators. Digit/control widths remain unchanged,
so touch targets stay fixed while the bank visually matches the width of the
mode selector below it.

## v017 G106 CAT foundation

NBD106 now has a deliberately G106-specific control path.

Supported now:
- selected-VFO frequency get/set: `0x25 0x00`
- selected-VFO mode/data/filter get/set: `0x26 0x00`
- five-byte packed-BCD G106 frequency format
- LSB / LSB-D / USB / USB-D / AM / CW

USB diagnostic console:
- `g106 help`
- `g106 state`
- `g106 link on|off`
- `g106 catlog on|off`
- `g106 getfreq`
- `g106 setfreq <Hz>`
- `g106 getmode`
- `g106 setmode lsb|lsb-d|usb|usb-d|am|cw`
- `g106 rxhex <FE FE ... FD>`
- `g106 txhex <FE FE ... FD>`

Radio writes are disabled at boot. UI operations still generate and log their
actual G106 frames, but nothing is written to Serial2 until `g106 link on`.

Copy/paste examples are in `tools/g106-console-examples.txt`.


## v018 hardware link and live state sync

The Settings -> G106 Connection row is now a real control screen rather than
a placeholder. The hardware link remains OFF at every boot for safety. It can
be enabled from the touchscreen or with `g106 link on`.

While the link is ON, NBD106 alternates selected-VFO frequency and mode queries
every 1.2 seconds. This lets front-panel changes on the G106 become authoritative
UI state without continuously polling unrelated radio data. In particular,
there is no S-meter polling.

The connection screen provides:
- hardware link ON/OFF
- manual `SYNC NOW`
- CAT frame log ON/OFF
- valid-reply connection status
- the fixed G106 P3 serial wiring reminder

Console addition:
- `g106 sync`

`g106 link on` also starts the automatic frequency/mode synchronization loop.


## v019 dim-text color correction

The development CYD still gave the secondary/dim text a cyan/greenish cast.
v019 changed the shared `textDim` token, but the physical CYD still showed a green cast.

v020 corrects both dim-theme tokens after on-device photo validation:
- `textDim` = `0xF300` (red-shifted orange-amber)
- `primaryDim` = `0xF300` (panel-compensated orange-amber for separators and inactive outlines)

Primary amber and all G106 CAT/synchronization behavior are unchanged.

## v021 reusable tuning wheels

The eight Operate-screen frequency columns are now instances of one
`FrequencyWheel` control. Each instance differs only by its position, displayed
digit index, and fixed step size: 10 MHz through 1 Hz. Up/down presses are hit
tested by the control itself and feed the existing G106 frequency-set path.


## v022 wheel/tone correction

- FrequencyWheel remains the reusable decade control introduced in v021.
- Touch target now covers the full upper and lower portions of each wheel; only a narrow center band is left for direct frequency-entry behavior.
- Removed the hard-coded legacy spinner/mode dim color. Wheel outlines, arrows, inactive mode outlines, and separators now use the theme `primaryDim` token.
- `primaryDim` is now `0xF300`, matching the red-shifted panel compensation used for dim amber text and eliminating the remaining green cast.


## v023 touch mapping

- Normal boot now uses a known-good CYD touch baseline: X 418..3722, Y 243..3742, Y inverted.
- Those endpoints map to the actual logical display corners (0,0) through (239,319).
- v023 installs that baseline once over any calibration saved by the older broken target solver.
- Touch Calibration remains available in Settings.
- The calibration wizard now solves its raw endpoints from the actual inset target coordinates instead of pretending the targets are at the screen corners.


## v024 VFO A/B behavior

- VFO A and VFO B each retain their own frequency and mode.
- The center Operate button shows the active VFO. If a memory is being viewed untouched, pressing it returns to that active VFO; otherwise it toggles A/B.
- Toggling sends the G106 VFO-select command and restores the cached frequency/mode for that VFO.
- Recalling a memory is temporary until frequency or mode is changed; the first edit promotes the recalled state into the active VFO without modifying the saved memory.


## v025 build fix

v025 is a compile-only correction to v024: `VfoState` now has an explicit constructor compatible with the configured toolchain, and the duplicate `openMemory(int)` declaration was removed. VFO A/B behavior is otherwise unchanged.


## v026 high-contrast themes

The Settings -> Theme row is now active. Each tap cycles the live UI through `NBD Amber`, `High Contrast`, and `HC Inverted`. The two new themes are strictly monochrome (black/white/gray), including error state, and use the same shared theme tokens as the rest of the UI. Theme selection is persisted in NVS, so the chosen theme is restored after reboot.


Release history is maintained in `CHANGELOG.md`.


## Web interface

The embedded responsive web UI mirrors NBD106 terminology and now supports memory management plus live VFO/frequency/mode controls through the same G106 controller used by the CYD.
