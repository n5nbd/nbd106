# Troubleshooting

## The radio does not connect

- Confirm the selected radio profile.
- Confirm radio power, CAT cable seating, and wiring.
- Confirm the expected CI-V address and 19200 baud configuration.
- Try the explicit G106 or G90 profile instead of Auto.
- Use `g106 help` in the serial console for diagnostics.

MemPuck should remain usable offline. A CAT failure that freezes memory management is a release-blocking defect.

## POTA refresh fails

A failure modal after a manual refresh means the bounded transfer, SD spool, or parse process did not complete. Dismiss it and continue using the previous good cache.

Check the serial log for the last completed stage:

```text
[pota] HTTP attempt=...
[pota] received=...
[pota] JSON parse begin...
[pota] cached=...
```

Common causes include network interruption, incomplete HTTP data, SD write failure, or malformed source data. Repeated refresh attempts must never lock the interface.

## SOTA works but POTA does not

This usually points to payload size, transfer completion, or SD spooling rather than shared source/list state. POTA responses are much larger than SOTA responses.

## The browser opens the wrong memory editor

The Radio information area opens an editor only for an actively recalled SD memory. VFO A, VFO B, POTA, and SOTA contexts ignore that shortcut. Version 1.0.0 includes the corrected source-aware behavior.

## Wi-Fi does not reconnect

- Confirm the saved SSID and password.
- Check station status in the serial log.
- Use the setup access point if station connection times out.
- Confirm the displayed hostname before using mDNS.

An upgraded unit can keep an older custom hostname. A new or reset unit defaults to `mempuck-XXXXXX`.

## SD database does not load

- Power down before reseating the card.
- Confirm `/nbd106/memories.json` exists and contains valid JSON.
- Restore the most recent export if validation fails.
- Never replace the database with a POTA or SOTA snapshot.
