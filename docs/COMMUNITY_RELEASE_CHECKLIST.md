# Headless MemPuck G106 Community Release Checklist

This checklist is for the first wider G106 community field-test announcement.

## Firmware/repository

- [ ] Release commit is on `main`.
- [ ] `HEAD...origin/main` reports `0 0`.
- [ ] Release tag exists: `mempuck-g106-v1.0.0`.
- [ ] Web-app build line shows current v026 assets.
- [ ] Published merged full-flash BIN exists.
- [ ] SHA-256 checksum published.
- [ ] GitHub release contains concise flashing instructions.

## Hardware documentation

- [ ] BOM reviewed against the actual prototype.
- [ ] SD reader exact module/photo added.
- [ ] CAT wiring photo added.
- [ ] Tip/ring/sleeve continuity photo added.
- [ ] XIAO pin wiring photo added.
- [ ] **External Wi-Fi antenna requirement is prominent.**
- [ ] 32 GB FAT32 known-good SD recommendation included.
- [ ] Power method documented.

## Enclosure

- [ ] Final puck dimensions measured.
- [ ] Screw-on lid tested.
- [ ] Cable slots fit actual CAT/USB cables.
- [ ] Zip-tie pull strain relief tested.
- [ ] Rear anti-push fingers tested.
- [ ] Electronics can be removed for SD service.
- [ ] Antenna placement checked for normal Wi-Fi range.
- [ ] Production STL files published on Printables when the enclosure is ready.
- [ ] Printables link added to the enclosure documentation.
- [ ] No editable CAD/STEP/source enclosure files included in the repository.

## User documentation

- [ ] Quick start tested by following it literally.
- [ ] Full wiring table checked against real hardware.
- [ ] Full-flash instructions tested on a clean XIAO if practical.
- [ ] First-boot AP instructions tested.
- [ ] Home Wi-Fi instructions tested.
- [ ] `http://mempuck.local/` documented with full `http://`.
- [ ] RIG guide updated.
- [ ] LIST/FAV/SKIP guide updated.
- [ ] POTA/SOTA guide updated.
- [ ] Frequency-pack workflow tested from a phone.
- [ ] APPEND and REPLACE warnings clear.
- [ ] Troubleshooting includes LIVE vs REST.
- [ ] Trusted-network/no-login warning included.

## Regression before announcement

- [ ] RIG digit tuning.
- [ ] Direct entry: `07074` → 7.074 MHz.
- [ ] Direct entry: `14230` → 14.230 MHz.
- [ ] OOB tune rejected with visible notice.
- [ ] VFO A / VFO B / MEM cycle.
- [ ] Mode changes.
- [ ] AF gain.
- [ ] ATT / NONE / PRE.
- [ ] Memory create/edit/delete.
- [ ] FAV.
- [ ] SKIP affects scan only.
- [ ] Tags and CLEAR.
- [ ] 0.25-second memory scan.
- [ ] Scan STOP preemption.
- [ ] POTA load/filter/scan.
- [ ] SOTA load/filter/scan.
- [ ] Frequency-pack APPEND.
- [ ] Frequency-pack REPLACE.
- [ ] AI-generated pack imports with FAV/SKIP sanitized.
- [ ] Export current database.
- [ ] Browser survives S3 reboot and returns to LIVE automatically.
- [ ] Linux browser.
- [ ] Android browser.
- [ ] iPhone/iPad browser.

## Community announcement

Include:

- what MemPuck does;
- G106-only scope of this hardware build;
- iOS/browser support;
- DIY source/build documentation;
- merged BIN for easy flashing;
- request for field-test reports;
- clear statement that users should attach the XIAO antenna;
- link to issue tracker / preferred feedback location.

Avoid promising enclosure availability until the production puck enclosure has passed assembly/service testing.
