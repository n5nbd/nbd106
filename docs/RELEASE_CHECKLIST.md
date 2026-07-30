# MemPuck G-Series 1.0 Release Checklist

## Completed release decisions

- [x] Product name: MemPuck
- [x] Edition name: G-Series
- [x] Release version: 1.0.0
- [x] Codename: Turken
- [x] Validated runtime baseline: v114 / firmware 0.1.32
- [x] Public UI and browser branding updated
- [x] New-device hostname prefix updated to `mempuck-`
- [x] Legacy data paths retained for compatibility
- [x] PolyForm Noncommercial License 1.0.0 included
- [x] Release documentation and logo included

## Final build verification

- [ ] Clean PlatformIO build completes.
- [ ] Firmware uploads successfully.
- [ ] Boot splash shows MemPuck and `1.0.0 Turken`.
- [ ] Browser header and About panel show MemPuck G-Series.
- [ ] Existing custom hostname remains unchanged after upgrade.
- [ ] A reset/new unit uses `mempuck-XXXXXX`.
- [ ] Existing `/nbd106/memories.json` loads unchanged.

## Radio smoke test

- [ ] G106 connects with the explicit G106 profile.
- [ ] G90 connects with the explicit G90 profile.
- [ ] Auto exposes only common modes.
- [ ] Front-panel changes synchronize to touchscreen and browser.
- [ ] CAT disconnect does not block offline operation.

## Regression test

- [ ] Browser single-click edits and double-click recalls SD memories.
- [ ] Browser Radio info-click opens only an actively recalled SD memory.
- [ ] Touchscreen memory info remains source-aware.
- [ ] SOTA refresh, filters, and load work.
- [ ] Normal POTA refresh completes.
- [ ] Interrupted POTA refresh returns control and preserves the previous cache.
- [ ] SD Card restores the permanent database after POTA or SOTA.
- [ ] Export, replace import, and append import pass.

## Publication

- [ ] Archive the exact source used for the build.
- [ ] Save the flashable binary.
- [ ] Record SHA-256 checksums.
- [ ] Tag the repository `v1.0.0`.
- [ ] Publish the release notes and known limitation.
