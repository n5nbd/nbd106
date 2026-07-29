# User Guide

## Radio operation

MemPuck starts the CAT connection automatically. A successful link keeps touchscreen and browser state synchronized with front-panel changes. When CAT is unavailable, MemPuck clearly reports the condition but keeps memory editing, import/export, source configuration, and offline operation available.

Use **Radio Connection** to select Auto, G106, or G90. An explicit profile is preferable when the connected model is known.

### Frequency and mode

- Touchscreen frequency digits use upper-half increment and lower-half decrement controls.
- Browser frequency digits provide arrow controls and mouse-wheel tuning.
- Mode buttons show only the modes available for the selected profile.
- Rapid browser tuning changes are coalesced before CAT transmission.

### Operating context

VFO A, VFO B, recalled SD memories, POTA entries, and SOTA entries are separate contexts. Memory information opens for editing only when an SD memory is actively recalled. It does not open stale SD data while a VFO, POTA, or SOTA entry is active.

## Permanent SD memories

The permanent database is stored at:

```text
/nbd106/memories.json
```

- Single-click a browser memory entry to edit it.
- Double-click to recall it and return to Radio.
- On the touchscreen, select an entry and use the load action.
- Use tags to organize memories and combine selected tags as an intersection filter.
- Use **Store** from a VFO context to create a memory from the current frequency and mode.

### Import and export

The browser exports the complete memory database. Import supports:

- **Replace** — validates the complete upload before replacement.
- **Append** — assigns new IDs and skips duplicate frequencies.

Keep an exported copy before large edits or upgrades.

## Scanning

Scanning steps through the active working list using the configured dwell time. The active source and filters determine the scanned list. Stop scanning before changing cables, powering down the radio, or editing the underlying list.

## POTA and SOTA

POTA and SOTA are temporary operating sources. They do not overwrite the SD memory database. Select **SD Card** to return to permanent memories.

A failed manual POTA refresh returns control, preserves the previous good cache, and displays a dismissible notice.

## Themes, brightness, and audio

Touchscreen and browser settings share one authoritative configuration. Theme, brightness, audio state, scan dwell, radio profile, and network settings persist across restarts. The original amber theme is now named **MemPuck Amber**; its stored index and colors are unchanged.

## Browser access

Use the IP address displayed by MemPuck or its configured mDNS name. New or reset devices default to `mempuck-XXXXXX`; upgrades preserve an existing saved hostname.
