# MemPuck G106 Bill of Materials

This is the known-good headless XIAO ESP32-S3 hardware configuration.

## Required electronics

| Qty | Part | Requirement / notes |
|---:|---|---|
| 1 | Seeed Studio XIAO ESP32-S3 | Standard XIAO ESP32-S3 target used by the firmware. |
| 1 | 2.4 GHz antenna | U.FL-compatible antenna for the XIAO ESP32-S3. Treat this as required hardware, not an optional range upgrade. |
| 1 | SPI microSD reader | **3.3 V**, 6-pin SPI module exposing `VCC`, `GND`, `CS`, `SCK`, `MISO`, `MOSI`. |
| 1 | microSD card | **Known-good test configuration: 32 GB, FAT32.** |
| 1 | G106 CAT/COM cable or pigtail | 3-conductor cable for the G106 3.5 mm stereo COM interface. Tip, ring, and sleeve must be identifiable. |
| 1 | USB-C cable | Data-capable cable for initial flashing; also usable for normal 5 V power. |
| 1 | 5 V USB power source | Clean USB power for normal operation if not powered from a computer. |

## Wiring/assembly supplies

- Fine stranded hookup wire.
- Header pins/socket headers or direct solder connections, according to your construction style.
- Heat-shrink tubing.
- Small zip ties for cable strain relief.
- Solder and flux.
- Multimeter with continuity mode — strongly recommended for identifying CAT cable tip/ring/sleeve.
- Optional small perfboard/carrier PCB if you do not want point-to-point wiring.

## Enclosure hardware

Final dimensions depend on the production enclosure, but the planned puck enclosure uses:

- Round printed body.
- Screw-on lid.
- Bottom cable-entry slots.
- Zip ties as pull-out strain relief.
- Internal retaining fingers behind the zip ties to resist cable push-in.
- Removable electronics assembly so the microSD card can be serviced.

See [ENCLOSURE.md](ENCLOSURE.md).

## Parts to avoid

### 5 V-only SD modules

Do not assume every inexpensive Arduino SD module is suitable. The current MemPuck wiring is a **3.3 V SPI system**.

Use a reader known to operate correctly from 3.3 V and with 3.3 V logic.

### Operating without the XIAO antenna

Do not treat the U.FL antenna as optional. The tested headless build requires an attached 2.4 GHz antenna for normal Wi-Fi range.

### Trusting CAT cable wire colors

Prototype cable colors are documented because they are useful for reproducing the tested unit, but **wire colors are not a standard**. Verify tip/ring/sleeve electrically before connecting a different cable.

## Known-good prototype details

The prototype used:

- XIAO ESP32-S3.
- External 2.4 GHz antenna on the XIAO U.FL connection.
- 3.3 V 6-pin SPI microSD reader.
- 32 GB microSD card.
- G106 CAT at 19200 baud.
