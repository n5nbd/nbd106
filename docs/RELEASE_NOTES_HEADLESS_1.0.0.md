# MemPuck G106 1.0.0 — Headless XIAO ESP32-S3 Release

Firmware:

```text
1.0.0 — Turken
```

Delivered web application:

```text
v026
```

Release tag:

```text
mempuck-g106-v1.0.0
```

# Hardware target

- Seeed Studio XIAO ESP32-S3.
- External 2.4 GHz U.FL antenna.
- 3.3 V SPI microSD reader.
- Xiegu G106 CAT/COM interface.

# Proven wiring

CAT:

```text
G106 TIP    -> XIAO D6 (TX)
G106 RING   -> XIAO D7 (RX)
G106 SLEEVE -> XIAO GND
```

SD:

```text
CS   -> D3
SCK  -> D8
MISO -> D9
MOSI -> D10
VCC  -> 3V3
GND  -> GND
```

# Major capabilities

## RIG

- Live G106 frequency/mode/state.
- Digit tuning.
- Direct frequency entry.
- Long-press digit scan.
- VFO A / VFO B / MEM context.
- Configurable small/large VFO steps.
- AF gain.
- ATT / NONE / PRE.

## LIST

- Persistent SD memory database.
- Create/edit/delete.
- Tags with AND/OR filtering.
- FAV.
- Scan-only SKIP.
- Manual stepping.
- Automatic scan down to 0.25-second dwell.

## SRC

- SD memories.
- POTA working source.
- SOTA working source.
- Band/mode/region filters.
- Refresh/load controls.
- Frequency-pack template.
- AI prompt.
- Append/replace import.
- Export current database.
- Legacy pack tolerance.
- Duplicate-frequency normalization.
- Imported FAV/SKIP sanitization.

## CFG

- Dark/light/hue browser themes.
- Browser-local tuning-step preferences.
- Shared scan dwell.
- Home Wi-Fi setup.
- Setup AP control.
- Radio/transport status.
- About/version information.

# Networking

- Setup AP: `mempuck`.
- Setup IP: `10.10.10.10`.
- Saved home Wi-Fi.
- mDNS: `http://mempuck.local/`.
- Persistent WebSocket state/command channel.
- REST fallback.
- Automatic WebSocket recovery after S3 reboot.

# Cross-platform testing

The delivered browser client was exercised on:

- Linux desktop browser.
- Android.
- iOS/iPadOS.

No native mobile application is required.

# Frequency safety

The current G106 HF control path rejects commands outside:

```text
0.550–30.000 MHz
```

Invalid tunes are rejected before they can become persistent commanded state.

# Memory data compatibility

Permanent database:

```text
/nbd106/memories.json
```

Current persistent database schema:

```text
3
```

Schema 2 databases migrate to schema 3 with SKIP defaulting to false.

# Release binary

A merged full-flash ESP32-S3 binary is supplied for users who do not want to install PlatformIO.

It is intended to be flashed at:

```text
0x0000
```
