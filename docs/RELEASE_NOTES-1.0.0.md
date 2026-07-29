# MemPuck G-Series 1.0.0 “Turken”

Released July 29, 2026.

MemPuck 1.0 is the first production release of the touchscreen memory manager and radio controller for Xiegu G-series radios.

## Included

- Dedicated touchscreen and browser control interfaces
- Automatic CAT startup with complete offline memory-management fallback
- Auto, G106, and G90 radio profiles
- Permanent SD memory database with editing, tags, filters, scanning, import, append, and export
- Shared A/B VFO, frequency, mode, preamp/attenuator, AF, brightness, and scan controls
- Cached and locally filtered POTA and SOTA sources
- Saved Wi-Fi, setup-AP fallback, editable hostname, and mDNS access
- Source-aware memory information behavior on touchscreen and browser
- Bounded POTA refresh handling with cache preservation and a dismissible failure notice

## Release baseline

Version 1.0.0 promotes development package v114 / firmware 0.1.32 after two-radio soak testing found no remaining show-stopping defects. The runtime changes for this release are intentionally limited to version and public-branding promotion.

## Compatibility

Existing schema-2 memory databases require no conversion. The legacy `/nbd106` SD path and internal preference namespaces remain in place.

## Operational limitation

POTA and SOTA depend on third-party network services and can fail independently of radio control. A failed refresh returns control, preserves the last good cache where available, and leaves permanent memories untouched.
