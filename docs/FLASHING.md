# Flashing MemPuck G106 Firmware

There are two supported approaches:

1. Flash the published **full merged binary** — easiest for most users.
2. Build from source with PlatformIO — intended for developers.

## Published full-flash binary

The release artifact is intended to be named similarly to:

```text
MemPuck-G106-v1.0.0-XIAO-ESP32-S3-full.bin
```

It is a merged ESP32-S3 image containing the bootloader, partition table, boot application data, and MemPuck firmware.

**Flash the merged image at address `0x0000`.**

### Install esptool

A common cross-platform approach is:

```bash
python -m pip install esptool
```

### Put the XIAO in bootloader mode if necessary

Seeed's documented recovery method is:

1. Hold **BOOT** on the XIAO ESP32-S3.
2. While still holding BOOT, connect USB.
3. Release BOOT after the board is connected.

Another supported method is to hold BOOT and press RESET.

Official Seeed bootloader instructions:

https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/#bootloader-mode

### Find the serial port

Linux examples often look like:

```text
/dev/ttyACM0
/dev/ttyACM1
```

Windows examples look like:

```text
COM5
```

macOS examples normally appear under `/dev/cu.*`.

### Flash the full image

Linux example:

```bash
python -m esptool --chip esp32s3 --port /dev/ttyACM0 write-flash 0x0000 MemPuck-G106-v1.0.0-XIAO-ESP32-S3-full.bin
```

Windows example:

```text
python -m esptool --chip esp32s3 --port COM5 write-flash 0x0000 MemPuck-G106-v1.0.0-XIAO-ESP32-S3-full.bin
```

Substitute the actual serial port and release filename.

When flashing is complete, reset/power-cycle the XIAO.

## Verify the release checksum

If a `.sha256` file is supplied, compare it before flashing.

Linux:

```bash
sha256sum MemPuck-G106-v1.0.0-XIAO-ESP32-S3-full.bin
```

The result should match the published checksum.

## Build from source with PlatformIO

Clone the repository and enter it:

```bash
git clone https://github.com/n5nbd/nbd106.git
cd nbd106
```

The headless target is:

```text
xiao_s3
```

Build and upload in one command:

```bash
pio run -e xiao_s3 -t upload
```

Then monitor the serial console:

```bash
pio device monitor -e xiao_s3
```

A normal headless boot identifies:

- Seeed Studio XIAO ESP32-S3.
- G106 UART on D6/D7 at 19200 8N1.
- SPI SD on D3/D8/D9/D10.
- SD mount/database status.
- G106 connection at CI-V `0x70`.
- Wi-Fi status.
- HTTP/WebSocket service startup.

## First boot after flashing

With no saved station credentials, MemPuck starts:

```text
SSID: mempuck
IP:   10.10.10.10
```

Connect to that network and browse to:

```text
http://10.10.10.10/
```

Then use **CFG → WI-FI** to join the desired local network.

## Firmware vs web-app version

The release currently displays both:

```text
FIRMWARE 1.0.0 · Turken
WEB APP v026
```

These are intentionally separate version identifiers.
