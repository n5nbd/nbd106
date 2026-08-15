# MemPuck G106 Wiring

This page documents the wiring proven on real hardware.

![Complete MemPuck G106 wiring overview](images/mempuck-g106-complete-wiring.svg)


## XIAO ESP32-S3 pin allocation

| XIAO pin | MemPuck function |
|---|---|
| D3 | SD card CS |
| D6 | G106 CAT TX from the XIAO |
| D7 | G106 CAT RX into the XIAO |
| D8 | SD card SCK |
| D9 | SD card MISO |
| D10 | SD card MOSI |
| 3V3 | SD reader power |
| GND | SD reader ground and G106 CAT ground |

The XIAO ESP32-S3 pin map identifies D6/D7 as UART TX/RX and D8/D9/D10 as SPI SCK/MISO/MOSI.

Official Seeed references:

- https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/
- https://wiki.seeedstudio.com/xiao_esp32s3_pin_multiplexing/

---

# G106 CAT cable

The G106 COM interface is a 3.5 mm stereo communication jack and operates at 19200 baud.

![G106 CAT TRS wiring](images/g106-cat-trs-wiring.svg)

## Proven signal mapping

| G106 3.5 mm TRS contact | XIAO connection | Signal direction |
|---|---|---|
| **TIP** | **D6** | XIAO TX → G106 |
| **RING** | **D7** | G106 → XIAO RX |
| **SLEEVE** | **GND** | Common ground |

### Prototype cable colors

The cable used during hardware validation measured:

| Prototype conductor | TRS contact | XIAO |
|---|---|---|
| **White** | TIP | D6 |
| **Red** | RING | D7 |
| Shield/sleeve | SLEEVE | GND |

**Do not assume another cable uses the same colors.**

Before connecting a new cable:

1. Put a multimeter in continuity mode.
2. Identify which conductor reaches the plug **tip**.
3. Identify which conductor reaches the **ring**.
4. Identify the **sleeve/ground** conductor.
5. Wire by contact/function, not by color.

## CAT electrical setup

Firmware configuration is fixed for this target:

```text
Radio: Xiegu G106
CI-V address: 0x70
Baud: 19200
Format: 8N1
```

The firmware uses the production G106 CAT implementation; there is no normal user-facing radio-profile selector on the headless build.

---

# SPI microSD wiring

Use a **3.3 V SPI microSD reader**.

![SPI microSD wiring](images/spi-microsd-wiring.svg)


| SD reader pin | XIAO ESP32-S3 |
|---|---|
| VCC / 3V3 | 3V3 |
| GND | GND |
| CS | D3 |
| SCK / CLK | D8 |
| MISO / DO | D9 |
| MOSI / DI | D10 |

Known-good firmware initialization uses:

```text
CS   = D3
SCK  = D8
MISO = D9
MOSI = D10
```

The SD card holds the persistent memory database at:

```text
/nbd106/memories.json
```

## SD card recommendation

The proven prototype used a:

```text
32 GB FAT32 microSD card
```

Start with that configuration when reproducing the build.

Power MemPuck down before removing or inserting the SD card.

---

# Wi-Fi antenna

Connect a compatible **2.4 GHz U.FL antenna** to the XIAO ESP32-S3.

The standard XIAO ESP32-S3 exposes a U.FL antenna connection. In field testing, operation without the antenna produced only very short usable Wi-Fi range. With the antenna installed, the prototype joined the home network normally with strong signal.

Install the antenna before final enclosure assembly and position the radiating element away from large conductive objects where practical.

---

# Wiring checklist before power-up

- [ ] CAT TIP continuity identified and connected to D6.
- [ ] CAT RING continuity identified and connected to D7.
- [ ] CAT SLEEVE connected to GND.
- [ ] SD reader is a 3.3 V module.
- [ ] SD CS connected to D3.
- [ ] SD SCK connected to D8.
- [ ] SD MISO connected to D9.
- [ ] SD MOSI connected to D10.
- [ ] SD VCC connected to 3V3.
- [ ] SD GND connected to GND.
- [ ] 2.4 GHz antenna attached to the XIAO U.FL connector.
- [ ] No exposed conductor can short against the enclosure or another pin.
