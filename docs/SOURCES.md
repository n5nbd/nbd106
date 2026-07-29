# POTA and SOTA Sources

POTA and SOTA are transient operating sources. They do not replace the permanent SD memory database.

## Shared behavior

- Source snapshots are cached locally.
- Filters are applied to the cached snapshot without another download.
- Manual refresh is the default.
- Optional refresh intervals are available.
- Selecting SD Card returns to the permanent memory list.
- Loading a source match tunes the radio and makes that entry the active context.

## POTA reliability behavior

POTA snapshots are substantially larger than SOTA snapshots. MemPuck writes the incoming POTA response to a temporary SD file with a fixed-size buffer rather than holding the complete body in heap memory.

A POTA refresh is accepted only when:

1. The HTTP request succeeds.
2. The complete announced payload is received.
3. The temporary SD file is written successfully.
4. JSON parsing succeeds.
5. The resulting records pass validation.

Connection, inactivity, and overall-operation deadlines ensure that failure returns control to the interface. On failure:

- HTTP/TLS resources are closed.
- The temporary file is removed.
- Refresh state is cleared.
- The previous good POTA cache remains available.
- A touchscreen-initiated refresh displays a dismissible notice.

## SOTA behavior

SOTA uses a two-hour snapshot window and accepts frequency fields represented as strings or JSON numbers. Frequencies are normalized defensively from MHz, kHz, or Hz before validation.

## Filtering

Available filters depend on the source. Empty filter groups mean **All**. When multiple filters are selected, the result must satisfy the active selections. A zero-match filter does not replace a previously usable working list.
