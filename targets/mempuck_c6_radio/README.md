# MemPuck G-Series — C6 radio-first target

This target exists to prove the G106 serial/CAT path before any headless web,
Wi-Fi, storage, or display abstraction is added.

It compiles the **current production** MemPuck G-Series CAT implementation
directly from the repository:

- `src/g106_civ.cpp`
- `src/g106_controller.cpp`
- their production headers under `include/`

It does **not** compile TFT, touch, UI, SD/LittleFS, Wi-Fi, mDNS, DNS, or web
code.

## Hardware

Recovered G106 cable wiring:

- red / TRS ring / G106 TX -> XIAO D7 / RX
- white / TRS tip / XIAO TX D6 -> G106 RX
- shield / TRS sleeve -> XIAO GND

UART: 19200 baud, 8N1.

## Test behavior

At boot the target enables the production controller and turns raw CAT logging
on for five seconds. You should see `[G106 TX]` frames immediately. A working
return path should also produce `[G106 RX]` lines and then `[state] ... connected=YES`.

After five seconds raw logging turns off automatically. The normal production
console remains available.

Useful commands:

- `g106 help`
- `g106 state`
- `g106 catlog on`
- `g106 sync`
- `g106 getfreq`
- `g106 setfreq 7074000`

## Build / flash / monitor

```bash
./build.sh
./upload.sh
./monitor.sh
```
