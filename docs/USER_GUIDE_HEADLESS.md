# MemPuck G106 User Guide

MemPuck G106 is designed as a browser application, not a collection of server-rendered pages. The browser receives the app from the XIAO ESP32-S3, then exchanges live radio state and commands through a persistent WebSocket connection.

The four main screens are:

```text
RIG · LIST · SRC · CFG
```

# RIG

## Frequency

The frequency display provides an up/down control for each digit.

A normal tap moves by that digit's place value.

A long press on a digit arrow starts continuous VFO tuning at that digit increment. Releasing the button does **not** stop the scan. The next control press stops scanning first.

## Direct entry

Press **DIRECT ENTRY**.

Supported examples:

```text
7.074       -> 7.074 MHz
07.074.000  -> 7.074 MHz
07074       -> 7.074 MHz
14230       -> 14.230 MHz
```

Digit-only entry follows the MemPuck display from the left and pads missing right-hand digits with zeros.

The current G106 HF control path accepts:

```text
0.550–30.000 MHz
```

An out-of-range tune is rejected, a notice is displayed, and the entry returns to the actual G106 frequency.

## Mode

The supported MemPuck G106 mode labels are:

```text
LSB
LSB-D
USB
USB-D
AM
CW
CWR
NFM
```

## VFO A / VFO B / MEM

The center RIG selector cycles through:

```text
VFO A → VFO B → MEM → VFO A
```

In VFO context:

- `<` / `>` use the configured small VFO step.
- `<<` / `>>` use the configured large VFO step.

In MEM context:

- `<` / `>` manually step through the active working list.
- `<<` / `>>` scan backward/forward through the active working list.

The working list can be the SD memory database, a filtered subset, POTA matches, or SOTA matches.

## AF volume

The **VOL** slider controls the G106 AF gain.

## Front end

The G106-specific front-end controls are:

```text
ATT · NONE · PRE
```

# LIST

LIST displays the active working list.

## Memory interaction

- **Tap** a memory to expand/collapse its details.
- **Double-tap** a memory to recall it into MEM context.
- Expanded entries expose FAV, SKIP, and EDIT.

## FAV

FAV is a local memory flag.

The FAV filter changes the real working set, not only what the browser draws. MEM stepping and scanning therefore remain inside the filtered result.

## SKIP

SKIP is **scan-only exclusion**.

A skipped memory:

- remains visible;
- remains editable;
- can be recalled;
- remains reachable with manual `<` / `>` stepping;
- is omitted only by automatic memory scan.

## Tags and filters

Use tag chips to filter memories.

The LIST supports AND/OR matching.

**CLEAR** removes active tag/FAV filters.

# SRC

SRC chooses what fills the working list.

## SD MEMORIES

Returns LIST to the permanent microSD memory database.

## POTA

POTA supplies live Parks on the Air spots.

Available controls include:

- band filters;
- mode filters;
- region filters;
- refresh interval;
- REFRESH NOW;
- LOAD MATCHES.

POTA matches are a temporary working source and do not overwrite permanent SD memories.

## SOTA

SOTA supplies live Summits on the Air spots.

The web app exposes the same practical filter model where the source data supports it:

- bands;
- modes;
- regions;
- refresh interval.

SOTA result sets are normally small, but the filters are available when useful.

## Frequency packs

Frequency packs are handled under:

**SRC → FREQUENCY PACKS**

Available tools:

- **COPY AI PROMPT**
- **DOWNLOAD TEMPLATE**
- **EXPORT CURRENT**
- **IMPORT + APPEND**
- **IMPORT + REPLACE**

See [FREQUENCY_PACKS.md](FREQUENCY_PACKS.md).

# CFG

## Display

Browser-local display choices:

```text
DARK · LIGHT · HUE
```

The hue slider is also browser-local.

Changing the theme on one device does not change another browser.

## Tuning steps

The configurable RIG button steps are browser-local.

Large step:

```text
1 MHz · 100 kHz · 10 kHz
```

Small step:

```text
1 kHz · 100 Hz · 10 Hz · 1 Hz
```

Digit-wheel increments always remain tied to their displayed place value.

## Scan

Scan dwell is stored on the MemPuck and shared by clients:

```text
0.25 · 0.5 · 1 · 2 · 5 · 10 seconds
```

## Wi-Fi

CFG can:

- scan networks;
- save/connect to a station SSID;
- forget the saved network;
- start/stop the setup AP;
- change the hostname/AP SSID.

The normal mDNS address is:

```text
http://mempuck.local/
```

## Radio status

This panel shows:

- G106 connected/offline state;
- CI-V `0x70`;
- 19200 baud;
- LIVE/REST browser transport;
- SYNC NOW.

The headless build is intentionally fixed to the G106. TFT-era profile-selection and routine CAT-link on/off controls are not exposed.

# LIVE vs REST

**LIVE** means the browser has a WebSocket connection to MemPuck.

**REST** is a slower fallback mode.

The browser includes connection timeout, heartbeat, reconnect, and fresh-state recovery. An already-open client should recover back to LIVE after an S3 reboot without requiring a page refresh.

# Multiple clients

More than one browser can connect to the MemPuck. The radio and S3 remain the authoritative state.

Remember that there is currently no per-user login/permission system. Any client that can reach MemPuck can issue radio commands.
