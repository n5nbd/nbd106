# MemPuck G106 Build and Bring-Up Guide

Build and prove each subsystem before putting the electronics into the enclosure. Do not assemble the entire puck first and then begin troubleshooting.

## 1. Required parts

Have these on the bench:

- Seeed Studio XIAO ESP32-S3
- compatible 2.4 GHz U.FL antenna
- 3.3 V SPI microSD reader
- known-good microSD card; the proven build used 32 GB FAT32
- G106 3.5 mm TRS CAT cable or pigtail
- fine hookup wire
- USB-C data cable
- multimeter with continuity mode
- soldering tools and heat-shrink
- small zip ties for final strain relief

See [BOM.md](BOM.md).

## Wiring overview

![Complete MemPuck G106 wiring overview](images/mempuck-g106-complete-wiring.svg)


## 2. Install the Wi-Fi antenna

Attach the 2.4 GHz antenna to the XIAO before normal Wi-Fi testing.

The prototype initially appeared functional without the antenna only at extremely short range. Treat the antenna as required hardware.

## 3. Identify the G106 CAT cable

Do **not** trust conductor colors.

With a multimeter in continuity mode, identify the TRS contacts:

```text
TIP
RING
SLEEVE
```

Wire them:

```text
G106 TIP    -> XIAO D6
G106 RING   -> XIAO D7
G106 SLEEVE -> XIAO GND
```

The proven prototype cable happened to use:

```text
White -> TIP  -> D6
Red   -> RING -> D7
```

Those colors are not a standard.

## 4. Wire the SPI SD reader

Use a reader intended for **3.3 V** operation.

```text
SD reader   XIAO ESP32-S3
---------   --------------
VCC         3V3
GND         GND
CS          D3
SCK         D8
MISO        D9
MOSI        D10
```

Inspect the board for solder bridges before applying power.

## 5. Prepare the SD card

Known-good prototype configuration:

```text
32 GB
FAT32
```

The firmware creates and uses:

```text
/nbd106/memories.json
```

The card does not need a preloaded database for first boot.

## 6. Flash MemPuck

Most builders should use the published merged release image.

See [FLASHING.md](FLASHING.md).

The merged image is flashed at:

```text
0x0000
```

Developers building from source use the PlatformIO environment:

```text
xiao_s3
```

## 7. First test without the G106

Before connecting the radio:

1. Insert the SD card.
2. Power the XIAO.
3. Confirm the `mempuck` Wi-Fi network appears if no home-network credentials are saved.
4. Connect to `mempuck`.
5. Browse to:

```text
http://10.10.10.10/
```

6. Confirm the web application loads.
7. Confirm the SD card is reported.

The radio may show offline. That is expected.

## 8. Verify persistent storage

Use LIST to create a temporary memory.

Confirm that it:

- appears normally;
- can be edited;
- remains after reboot.

If persistence fails, stop and troubleshoot the SD subsystem before moving on.

## 9. Connect the G106

Power down before the first CAT connection.

1. Plug the continuity-verified TRS cable into the G106 **COM** jack.
2. Connect the MemPuck end.
3. Power the G106.
4. Power MemPuck.

A healthy unit should identify:

```text
G106
CI-V 0x70
19200 baud
```

## 10. CAT smoke test

From RIG:

1. Move a low-order frequency digit once and verify the physical G106 changes.
2. Change mode.
3. Adjust VOL.
4. Test ATT / NONE / PRE.

Then test direct entry:

```text
07074 -> 7.074 MHz
14230 -> 14.230 MHz
```

Do not test scanning until ordinary command/readback control is reliable.

## 11. Memory smoke test

Verify:

- double-tap recall;
- manual `<` and `>` stepping;
- FAV;
- SKIP;
- tag filtering;
- CLEAR.

SKIP affects automatic scan only.

## 12. Scan test

Start at 1 second dwell.

After that works, test:

```text
0.5 seconds
0.25 seconds
```

The supported minimum is 0.25 seconds.

While scanning, press a normal control once. The first press should stop the scan and be consumed. Press again to perform the normal control action.

## 13. Home Wi-Fi

From CFG:

1. Scan for the desired network.
2. Save/connect.
3. Reconnect the phone/computer to that network.
4. Browse to:

```text
http://mempuck.local/
```

The header should normally report:

```text
LIVE
```

## 14. Source test

Under SRC:

- load POTA;
- apply at least one filter;
- LOAD MATCHES;
- return to SD MEMORIES;
- load SOTA;
- return to SD MEMORIES.

POTA/SOTA are temporary working lists and do not overwrite the permanent SD memory database.

## 15. Frequency-pack test

Before testing REPLACE, export the current database.

Verify:

- DOWNLOAD TEMPLATE;
- EXPORT CURRENT;
- APPEND a small valid pack;
- newly imported entries begin with FAV/SKIP off.

Use REPLACE only when replacing the permanent memory list is actually intended.

## 16. Reboot/reconnect test

Leave the browser open and reboot/power-cycle the XIAO.

The browser should reconnect automatically and return to:

```text
LIVE
```

without requiring a manual reload.

## 17. Enclosure assembly

Only after the electronics pass the previous tests should they be installed in the enclosure.

The production concept uses:

- round puck body;
- screw-on lid;
- bottom cable-entry slots;
- zip-tie pull-out strain relief;
- retaining fingers behind the zip tie to resist cable push-in;
- removable electronics for SD-card service.

Printable STL files will be linked from the MemPuck Printables page when the production enclosure is ready. Editable enclosure CAD/STEP/source files are not distributed in the repository.

## Final acceptance checklist

- [ ] Wi-Fi antenna installed.
- [ ] SD database survives reboot.
- [ ] G106 detected at CI-V 0x70.
- [ ] Frequency read/write works.
- [ ] Mode works.
- [ ] AF gain works.
- [ ] ATT / NONE / PRE work.
- [ ] LIST recall works.
- [ ] FAV works.
- [ ] SKIP affects scan only.
- [ ] 0.25-second scan works.
- [ ] Scan STOP behavior works.
- [ ] POTA works.
- [ ] SOTA works.
- [ ] Frequency-pack export works.
- [ ] Browser returns to LIVE after reboot.
- [ ] Cable strain relief does not load solder joints.
