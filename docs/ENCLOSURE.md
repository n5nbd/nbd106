# MemPuck G106 Enclosure — Design Brief

**Status:** mechanical concept established; final production enclosure and Printables listing pending.

The enclosure design itself is a MemPuck product asset. Editable CAD/STEP/source files are **not** part of the open firmware/electronics repository. Once the production puck enclosure is complete, printable STL files will be distributed from the MemPuck Printables page and linked from this documentation.

The enclosure is intentionally going to look like a literal puck.

That gives the MemPuck name both meanings:

- the Puck character/artwork used by the project;
- a hockey-puck-shaped radio accessory.

# Design goals

- Low, round printed body.
- Screw-on lid.
- No need to permanently capture the CAT/power cables.
- Electronics removable for SD-card service.
- Positive strain relief in both directions.
- Wi-Fi antenna kept away from cable bundles/large metal where practical.
- USB-C accessible for flashing/service.
- Assembly should be reproducible by a hobbyist without exotic hardware.

# Planned cable-entry system

External cables drop into open slots in the lower enclosure before the lid is installed.

Each cable path uses two mechanical features:

1. **Zip-tie pull-out stop**  
   A zip tie around the cable bears against enclosure features so an external pull cannot transfer directly to solder joints/connectors.

2. **Rear retaining fingers**  
   A second set of fingers/features behind the zip tie prevents the cable from being pushed deeper into the enclosure.

The lid then closes over/captures the cable path.

This provides practical two-way strain relief without a permanently molded cable gland.

# Serviceability

The internal assembly should lift out after removing the screw-on lid.

Primary service case:

```text
remove lid → lift electronics → change SD card → reinstall
```

Avoid gluing the SD reader or XIAO permanently into the shell.

# Openings/features to preserve

The final model should account for:

- USB-C service/power access.
- G106 CAT cable exit.
- Wi-Fi antenna location.
- SD-card service path.
- Optional future reset/service access if needed.

The current firmware does not require user-facing mechanical buttons for normal operation.

# Fastener concept

Use a screw-on lid rather than snap tabs.

Final screw count/size and inserts will be chosen after the assembled electronics are measured.

Potential approaches:

- printed self-tapping screw bosses for early prototypes;
- heat-set inserts for repeated service in production units.

# Antenna placement

The XIAO ESP32-S3 uses an external 2.4 GHz antenna.

Do not bury the antenna directly under:

- large metal fasteners;
- a metallic label;
- the SD reader shield/large ground plane;
- tightly bundled external cables.

Final RF placement should be checked on the assembled enclosure by confirming normal Wi-Fi range and stable LIVE WebSocket operation.

# Production enclosure availability

When the production enclosure is ready, this page will link to the MemPuck **Printables** listing for printable STL files.

The repository will not distribute editable CAD/STEP/source models.

Builders who make their own enclosure should allow room for:

- the assembled XIAO and wiring;
- the SPI SD reader;
- cable bend radius;
- the external Wi-Fi antenna;
- USB-C service/power access;
- G106 CAT cable routing;
- access to remove the electronics for SD-card service.

# Documentation photos to capture during the first build

For the community build guide, photograph:

1. Bare XIAO ESP32-S3 with antenna attached.
2. SD reader module, pin labels visible.
3. XIAO-to-SD wiring.
4. G106 CAT plug tip/ring/sleeve continuity identification.
5. CAT cable solder/wire termination.
6. Completed electronics before enclosure.
7. Zip-tie strain relief.
8. Rear anti-push fingers.
9. Electronics seated in lower puck.
10. Lid installation.
11. Completed MemPuck beside the G106.

Those photographs will make the DIY instructions much easier to follow and will also show prospective buyers exactly what assembly they can avoid by purchasing a finished unit.
