# MemPuck G106 Troubleshooting

Start with the layer closest to the hardware. Do not debug the browser before confirming power, SD, CAT, and Wi-Fi.

# No useful Wi-Fi range

## Symptom

MemPuck works only within a few feet or repeatedly drops clients.

## Check

**Verify the 2.4 GHz U.FL antenna is installed on the XIAO ESP32-S3.**

The antenna is required for the current headless hardware build.

Also inspect:

- U.FL connector fully seated;
- antenna not pinched/damaged;
- antenna not buried directly against a large conductive surface.

# Cannot reach 10.10.10.10

The setup IP exists only while the MemPuck AP is active.

If MemPuck successfully joined a saved home network, the setup AP normally stops.

Try:

```text
http://mempuck.local/
```

or use the DHCP address printed in the serial log / shown in CFG.

# Cannot reach mempuck.local

First type the complete URL:

```text
http://mempuck.local/
```

Some browsers do not infer the `http://` scheme for local names.

If the hostname still fails, use the DHCP IP address.

If the IP works but clients on another network cannot connect, check router/VLAN/IoT isolation rules.

# Header says REST

**REST** is the fallback transport. Normal operation should report **LIVE**.

The client automatically:

- times out stuck WebSocket connections;
- uses a heartbeat;
- falls back to REST temporarily;
- retries WebSocket;
- requests a fresh state snapshot after reconnect.

If REST persists:

1. Verify normal LAN connectivity.
2. Leave the page open for a reconnect attempt.
3. Reload once if necessary.
4. Check the serial log for WebSocket connect/disconnect messages.

# Web page looks older than the flashed firmware

Normal release builds regenerate and embed the `webapp/` assets before compiling the `xiao_s3` target.

For developers, a build should print a line beginning:

```text
[webapp] embedded ...
```

The release build that introduced web app v026 showed an `index_html` source size around 19010 bytes.

If developing from source and the browser appears to serve old assets, verify the local `webapp/` version and build pipeline before blaming browser cache.

# G106 does not respond

Check in this order:

1. G106 is powered on.
2. CAT cable is plugged into the G106 **COM** jack.
3. TIP continuity → XIAO D6.
4. RING continuity → XIAO D7.
5. SLEEVE → XIAO GND.
6. No cable-color assumptions were made without continuity testing.
7. Serial monitor reports the G106 profile and CI-V address `0x70`.
8. CAT speed is 19200 baud.

A healthy connection normally logs:

```text
[XIEGU] connected at CI-V address 0x70 profile=G106
```

# Radio responds but browser frequency briefly jumps backward

Current firmware includes commanded-state reconciliation to suppress stale G106 CAT readbacks after a tune.

If a current release repeatedly shows old/new/old frequency bounce:

- confirm the browser is running the current web-app version;
- confirm transport is LIVE;
- capture serial `[rig] ignoring lagging ...` messages for diagnosis.

# Out-of-band direct tune

The current web client/backend rejects HF tuning outside:

```text
0.550–30.000 MHz
```

A rejected tune should:

- show a command-failed notice;
- leave the physical G106 untouched;
- restore the displayed/entry frequency to actual radio state.

# SD card not detected

Check:

```text
CS   D3
SCK  D8
MISO D9
MOSI D10
```

Also verify:

- reader is a 3.3 V SPI module;
- VCC is connected to 3V3;
- grounds are common;
- card is inserted;
- card is formatted appropriately.

Known-good test configuration:

```text
32 GB FAT32
```

A healthy boot prints SD mount size and memory-database load status.

# MEMORY DB ERROR

MemPuck intentionally does not silently overwrite an existing invalid database.

The save process uses:

```text
/nbd106/memories.json
/nbd106/memories.bak
/nbd106/memories.tmp
```

If the primary is missing but a valid backup exists, firmware attempts recovery.

If both primary/backup are unusable, MemPuck falls back to RAM defaults while leaving SD data in place for manual recovery.

Before repair, make a copy of the SD card.

# Some memories do not scan

Check **SKIP**.

SKIP intentionally affects automatic scan only.

Also check LIST filters:

- FAV
- tags
- AND/OR

Manual `<` / `>` stepping should still reach SKIP memories if they are part of the active working list.

# Scan feels uneven

Mode changes can take longer to settle than frequency-only hops. At fast dwell settings, an occasional audible cadence hesitation can correspond to the G106 confirming a mode transition.

The supported practical minimum is 0.25 seconds. Correct state is favored over mathematically perfect timing.

# Scan cannot be stopped

On current firmware, the first control press during automatic memory scan is consumed solely as STOP.

If scan does not stop promptly:

- capture serial output;
- verify LIVE/REST state;
- power-cycle only if the UI becomes truly unreachable.

# XIAO serial port missing / firmware will not flash

Use the XIAO ESP32-S3 bootloader recovery method:

1. Hold BOOT.
2. Connect USB while holding BOOT.
3. Release BOOT after connection.

Or hold BOOT and press RESET.

Seeed reference:

https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/#bootloader-mode
