# MemPuck G-Series

![MemPuck G-Series](assets/mempuck-g-series-logo-web.png)

**Touchscreen memory manager and radio controller for Xiegu G-series radios**

MemPuck combines a dedicated touchscreen controller with a local browser interface for managing memories, tuning a connected radio, and working with live POTA and SOTA activation snapshots.

## Release

**Version 1.0.0 — “Turken”**  
Released July 29, 2026.

This production release promotes the field-tested v114 / firmware 0.1.32 baseline without changing the stable POTA, SOTA, source-state, radio-profile, or memory-info behavior. The release changes public branding, promotes the firmware version to 1.0.0, and adds final documentation.

## Supported radios and hardware

- Xiegu G106
- Xiegu G90
- Seeed Studio ESP32-S3 3.5-inch CYD, 320 × 480 resistive touchscreen
- microSD card for the persistent memory database and bounded POTA transfer storage
- Local Wi-Fi or the controller's setup access point for browser operation

Radio support is selected under **Radio Connection**:

- **Auto** probes the supported CI-V addresses and exposes the common mode set.
- **G106** uses the G106 profile and mode set.
- **G90** enables the G90 profile, including its additional supported modes.

## Main capabilities

- Starts the CAT link automatically while remaining fully usable offline.
- Controls frequency, mode, VFO, preamp/attenuator, AF level, and memory scanning.
- Stores, edits, filters, imports, appends, exports, recalls, and scans SD memories.
- Provides shared touchscreen and browser controls backed by the same state.
- Uses cached, locally filtered POTA and SOTA source lists without altering permanent memories.
- Preserves the last good POTA cache and returns control after a failed refresh.
- Reconnects to saved Wi-Fi and supplies a setup-AP fallback.
- Supports editable hostname and mDNS access.

## Browser access

New or reset units use a default hostname resembling:

```text
mempuck-XXXXXX
```

Existing saved custom hostnames are preserved during upgrade. Open the displayed IP address or the configured `.local` address in a browser.

## Documentation

- [Installation](docs/INSTALLATION.md)
- [User guide](docs/USER_GUIDE.md)
- [POTA and SOTA sources](docs/SOURCES.md)
- [Troubleshooting](docs/TROUBLESHOOTING.md)
- [Release notes](docs/RELEASE_NOTES-1.0.0.md)
- [Release checklist](docs/RELEASE_CHECKLIST.md)
- [Upgrade and compatibility notes](docs/UPGRADING.md)
- [Branding guide](docs/BRANDING.md)
- [License](LICENSE)

## Data compatibility

The permanent memory database remains at:

```text
/nbd106/memories.json
```

The legacy internal path is intentionally retained in 1.0 to avoid an unnecessary data migration. The internal `nbd` namespace, NVS keys, and established repository working path are likewise retained. These are implementation details, not the public product name.

Before upgrading or making extensive memory edits, export the database through the browser or copy it from the SD card.

## License and independence

MemPuck is released under the PolyForm Noncommercial License 1.0.0. Xiegu product names are used only to describe compatibility. MemPuck is an independent project and is not affiliated with or endorsed by Xiegu.
