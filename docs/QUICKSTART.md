# MemPuck G106 Quick Start

This guide assumes the MemPuck hardware is already assembled and the release firmware is installed.

## 1. Power and connect

1. Connect the MemPuck CAT cable to the G106 **COM** jack.
2. Install the 2.4 GHz antenna on the XIAO ESP32-S3.
3. Insert the prepared microSD card.
4. Power the G106.
5. Power MemPuck through the XIAO USB-C connector.

On a new unit with no saved home network, MemPuck starts an open Wi-Fi access point named:

```text
mempuck
```

Its setup address is:

```text
http://10.10.10.10/
```

If the browser does not recognize a local hostname automatically, type the full `http://` prefix.

## 2. Open MemPuck

Connect your phone/tablet/computer to the `mempuck` Wi-Fi network, then open:

```text
http://10.10.10.10/
```

The header should eventually report the G106 as connected and the browser transport as **LIVE**.

**LIVE** means the persistent WebSocket connection is active.

**REST** means the browser is temporarily using the slower fallback path. MemPuck normally returns to LIVE automatically when the WebSocket connection recovers.

## 3. Put MemPuck on your home Wi-Fi

Open:

**CFG → WI-FI**

1. Press **SCAN**.
2. Choose your SSID.
3. Enter the Wi-Fi password.
4. Press **SAVE & CONNECT**.

When the station connection succeeds, the setup AP normally stops. Reconnect your phone/computer to the home network and browse to:

```text
http://mempuck.local/
```

The DHCP address shown in CFG or the serial console also works.

If your router isolates IoT/device networks, a client on another VLAN may not be able to reach MemPuck even though MemPuck itself is connected.

## 4. Verify radio control

On **RIG**:

1. Tap a frequency digit arrow once. The G106 should move by that digit's place value.
2. Select a mode.
3. Adjust **VOL**.
4. Test **ATT / NONE / PRE**.
5. Tap the center selector to move through **VFO A → VFO B → MEM**.

Do not continue troubleshooting the browser until the physical G106 and CAT cable are known to work.

## 5. Try a memory

Open **LIST**.

- Tap a memory once to expand it.
- Double-tap a memory to recall it and return to RIG in MEM context.
- `<` and `>` manually step through the active working list.
- `<<` and `>>` scan backward/forward while in MEM context.

## 6. Fast scan

Scan dwell is configured under:

**CFG → SCAN**

Supported dwell choices:

```text
0.25 / 0.5 / 1 / 2 / 5 / 10 seconds
```

The tested practical minimum is **0.25 seconds**.

The first control press while an automatic memory scan is running is consumed as **STOP**. Press the control again to perform its normal function.

## 7. Live sources

Open **SRC** for:

- **SD MEMORIES**
- **POTA**
- **SOTA**
- **FREQUENCY PACKS**

POTA and SOTA can be locally filtered and loaded as the active working list without rewriting your permanent SD memories.

## 8. Make a backup

Before large memory changes:

**SRC → FREQUENCY PACKS → EXPORT CURRENT**

Save the resulting JSON file somewhere safe.
