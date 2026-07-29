# MemPuck G-Series Changelog

This file is the cumulative release history for MemPuck G-Series. Historic development entries retain the former NBD-106 name where it accurately describes those builds.

## v115 — Firmware 1.0.0 “Turken” — 2026-07-29

- Promoted the field-tested v114 baseline to the first production release as **MemPuck G-Series**.
- Replaced user-facing NBD106/NBD-106 branding on the touchscreen, browser, About screens, serial console heading, and network User-Agent strings.
- Changed the default hostname and setup AP for new or reset units to `mempuck-XXXXXX`; existing saved custom hostnames remain unchanged.
- Renamed the amber theme to **MemPuck Amber** without changing its colors or stored theme index.
- Retained the internal `nbd` namespace, NVS keys, repository working path, and `/nbd106` SD paths to avoid migration risk in the 1.0 release.
- Added the MemPuck G-Series release documentation, MIT license, release checklist, and initial Puck character logo asset.
- Release codename: **Turken**.

## v114 — Firmware 0.1.32

- Replaced the blocking POTA `writeToStream()` transfer with a fixed-buffer, deadline-supervised SD spool.
- Added connection, inactivity, and total-refresh limits so a failed POTA request always returns control to the radio UI.
- Verifies the complete announced payload before parsing and preserves the previous good cache on every failure.
- Guarantees HTTP/TLS shutdown and temporary-file cleanup on incomplete downloads, SD errors, and parse failures.
- Shows a dismissible failure modal for touchscreen-initiated POTA refreshes without disturbing SOTA, info-click, or source behavior.

## v113 — Firmware 0.1.31

- Restricted the web RADIO information-area editor shortcut to an actively recalled SD memory.
- VFO A, VFO B, POTA, and SOTA contexts now ignore clicks in that area.
- Retained the existing CYD behavior and radio-profile selector.

## Conventions

- `vNNN` identifies the incremental installer/package revision used during development.
- Firmware versions are the user-visible semantic versions shown at boot and in both About screens.
- Entries are listed newest first.
- Skipped package numbers were not published as standalone releases.
- v100 is retained in history because it was published and then explicitly reverted by v101.

## v112 — Firmware 0.1.30

- Replaces unreliable automatic G90/G106 identity inference with a persisted Auto / G106 / G90 radio profile selector.
- Renames the CYD and web configuration section to RADIO CONNECTION and places the profile selector inside it.
- Auto probes both supported CI-V addresses but exposes only common modes; explicit G90 enables CWR/NFM and explicit G106 hides them.
- Keeps the v111 CYD SD-memory information-area behavior unchanged; no web info-click change is included.

## v111 — Firmware 0.1.29

- Restricts the RADIO memory-information hit area to an actively recalled SD-card memory.
- VFO A, VFO B, POTA, and SOTA contexts no longer open a stale previously selected memory.

## v110 — Firmware 0.1.28

- Spools POTA HTTPS responses to the mounted SD card before JSON parsing, avoiding large contiguous heap allocations on repeated refreshes.
- Retains the previous good POTA cache if download, SD write, or JSON parsing fails.
- Replaces address-only radio identification with a read-only tuner-capability probe: G90 responds with tuner state; G106 rejects or times out.
- Keeps the G90-only CWR and NFM controls tied to confirmed model detection.

## v109 — Firmware 0.1.27

- Added automatic G106/G90 detection from the responding CI-V radio address.
- Added G90-only CWR and NFM mode read/write support while keeping them hidden for G106.
- Shortened LSB-D and USB-D mode-button labels to L-D and U-D.
- Added staged POTA HTTP, receive, JSON, rejection, cache, and heap diagnostics matching the SOTA diagnostics.

## v107 — Firmware 0.1.26

- Made the web RADIO memory-information area open the selected SD memory in the editor.
- Made editor Cancel return to RADIO when opened there.
- Allowed an explicitly opened inactive POTA or SOTA panel to remain visible while its filters and refresh controls are adjusted.
- Restored the active source panel when SOURCES is left and reopened.

## v106 — Firmware 0.1.25

- Accepted valid spots exactly on configured HF upper band edges, including 14.350 MHz.
- Continued rejecting VHF and unsupported FM spots.

## v105 — Firmware 0.1.24

- Accepted SOTA frequency fields supplied as JSON numbers or strings.
- Added defensive MHz/kHz/Hz normalization and detailed rejection counters.
- Changed POTA and SOTA refresh defaults to Manual, including a one-time upgrade migration.

## v104 — Firmware 0.1.23

- Corrected the SOTA request window from 192 hours to 2 hours.
- Added HTTP receive, JSON parse, acceptance, cache, and heap diagnostics.

## v103 — Firmware 0.1.22

- Added the POTA-style cached multi-filter and refresh workflow to SOTA on CYD and web.
- Made CYD SOTA LOAD MATCHES select the first result, tune it, and open RADIO.

## v102 — Firmware 0.1.21

- Made CYD POTA LOAD MATCHES select match 1, tune it, and open RADIO.
- Made web POTA/SOTA source panels persistent representations of the active source rather than closable dialogs.
- Kept SD CARD selection routed directly to LIST.

## v101 — Firmware 0.1.20

- Reverted the v100 frozen-list implementation and restored the stable v099 cache/list behavior.
- Retained the improved two-line CYD POTA status layout.

## v100 — Firmware 0.1.19

- Tried freezing the active POTA working list while background refreshes updated only the cache.
- Split CYD status into match/cache and age/next-refresh lines.
- This implementation was reverted in v101 because its additional vector allocation could hang initial refresh.

## v099 — Firmware 0.1.18

- Removed the duplicate POTA count beside the CYD refresh selector.
- Expanded the refresh selector and retained one dedicated count line below.

## v098 — Firmware 0.1.17

- Made memory-editor Cancel return to the page that opened the editor.
- Added the cached POTA picker and refresh controls to the CYD.
- Shared POTA cache, filters, and refresh schedule between CYD and web.

## v097 — Firmware 0.1.16

- Made STORE a normal non-selected action.
- Showed STORE only while VFO A or VFO B is the active context.

## v096 — Firmware 0.1.15

- Added a cached full POTA snapshot and local filtering.
- Added Manual/5/10/15/30/60-minute refresh selection and REFRESH NOW.
- Retained the last valid cache after failed or malformed refreshes.
- Added cache age, match count, next refresh, capacity, and heap diagnostics.

## v095 — Firmware 0.1.14

- Prevented zero-match POTA filters from replacing the active working list.
- Kept the operator on the filter page when no entries match.

## v094 — Firmware 0.1.13

- Added POTA band, mode, and region filter clouds to web and CYD.
- Applied selected-filter inversion consistently and kept empty filter groups equivalent to ALL.

## v093 — Firmware 0.1.12

- Added CI-V `0x1A 0x06` data-mode polling.
- Combined base LSB/USB readback with the data flag to report LSB-D and USB-D correctly.
- Kept mode-write behavior unchanged.

## v092 — Firmware 0.1.11

- Renamed the web RADIO action from SET to STORE.
- Switched normal frequency and mode readback to legacy CI-V `0x03` and `0x04` for reliable front-panel synchronization.
- Continued accepting selected-VFO `0x25`/`0x26` replies.

## v091 — Firmware 0.1.10

- Enabled Enter in Direct Frequency to tune the radio.
- Renamed the web action workflow so STORE opens a new unsaved memory seeded from current frequency and mode.

## v090 — Firmware 0.1.9

- Added web export of `memories.json`.
- Added fully validated transactional replace import.
- Added append import with fresh IDs and duplicate-frequency skipping.
- Applied a 256 KiB upload limit.

## v089 — Firmware 0.1.8

- Replaced submenu/dialog BACK controls with `X` on CYD and web.
- Preserved true navigation controls where Back still represents page navigation.

## v088 — Firmware 0.1.7

- Added complete browser-side Wi-Fi management: scan, save/connect, forget, and AP start/stop.
- Added an editable hostname shared by station mode, mDNS, and the AP SSID.
- Kept the unique default hostname format `nbd106-XXXXXX`.

## v087 — Firmware 0.1.6

- Started the G106 CAT link automatically while retaining offline operation.
- Attempted the saved Wi-Fi network at startup and opened the setup AP when credentials were absent or connection timed out.
- Retried station Wi-Fi in the background while the AP remained available.
- Added detailed Wi-Fi state and fallback diagnostics.

## v086 — Firmware 0.1.5

- Removed the duplicate web RADIO status-card box.
- Reduced every CYD and web theme to exactly two colors: background and primary.
- Standardized selected controls as strict foreground/background inversions.

## v085 — Firmware 0.1.4

- Replaced the ineffective RF-gain slider with shared ATT / NONE / PRE controls.
- Added CI-V ATT and PRE query/control support to CYD and web.
- Added radio-state polling so front-panel ATT/PRE changes are reflected in both interfaces.
- Softened selected-state fills and aligned selected tags with active mode buttons.

## v084 — Firmware 0.1.3

- Added web frequency tuning wheels for all eight frequency digits, with upper/lower arrow controls and mouse-wheel tuning.
- Web tuning changes are reflected immediately and coalesced before CAT transmission.
- Changed SD memory-list behavior: single-click opens the memory editor; double-click loads the memory into the radio and returns to RADIO.
- Added shared AF gain and RF gain controls to the CYD Audio page and web CONFIG panel.
- Added CI-V 0x14 AF/RF level query, set, parsing, polling, and console diagnostics.
- Removed squelch from the shared model and both user interfaces.
- Firmware version 0.1.3 remains centrally sourced for boot, CYD About/splash, and web About.

## v083 — Firmware 0.1.2

- Validated direct G106 CAT operation on GPIO35 RX / GPIO22 TX with destination address 0x70, 19200 baud, 8N1.
- Increased live synchronization to 250 ms frequency polling and 750 ms mode polling.
- Added coalesced operator writes so rapid digit taps send only the newest pending frequency.
- Spaced VFO, frequency, and mode writes by 35 ms instead of issuing back-to-back CAT frames.
- Disabled verbose CAT logging by default while retaining `g106 catlog on` for diagnostics.
- Ignored local echoed controller frames; only directional radio replies update state.
- Suppressed revisions for unchanged poll replies, eliminating redundant display work.
- Replaced full Operate-screen redraws with partial updates of changed frequency digits, the mode strip, source/status, and identity/navigation regions.
- Firmware version 0.1.2 is sourced centrally for boot, CYD About/splash, and web About.

## v082 — Firmware 0.1.1

- Restored visible firmware versioning on the boot log, CYD About screen, splash, and web About screen.
- Added a single `nbd_version.h` version source for firmware-visible version strings.
- Disabled the Arduino-ESP32 default UART RX internal pull before every UART2 `begin()` because GPIO35 has no internal pull resistor.
- Added physical GPIO35 line sampling after every read-only probe query, reporting idle state, low samples, and transitions independently of UART decoding.
- Retained GPIO35 RX / GPIO22 TX, 19200 baud, the bounded read-only protocol sweep, and raw-byte logging.

## v081 — Firmware 0.1.0

- Restored the verified CYD P3 GPIO35 RX / GPIO22 TX wiring and 19200 8N1 baseline.
- Added raw UART RX byte logging that does not depend on CI-V framing or parser acceptance.
- Added `g106 probe`, a bounded read-only sweep of 8N1/8N2, addresses 0x70/0x88/0xA4/broadcast, and 0x25/0x26/0x03/0x04 queries.
- Normal polling and UI write frames are blocked during the probe; the hardware link is forced OFF when the probe completes.
- Added `g106 rawlog on|off` and probe state to the diagnostic console.
- First non-alpha software baseline.
- Promoted the validated v080 software state to version 0.1.0 with no functional changes.
- CYD and web interfaces share authoritative radio, list/source, theme, scan, and configuration state.
- Permanent SD memories plus POTA and SOTA transient list sources are operational.
- Shared PREV/NEXT stepping and configurable scanning are operational.
- Six persisted UI themes are available across CYD and web.
- Wi-Fi configuration and web-server control remain on the CYD; the web displays network status.
- Memory browsing/editing, tag filtering, source selection, frequency/mode controls, A/B VFO state, CAT controls, brightness, audio controls, and scan dwell configuration are present.
- This release is the feature-complete pre-radio baseline. Further changes are expected to be hardware-validation fixes and usability polish once the G106 cable is available.

## v080 — Firmware 0.0.80-dev

- Web CONFIG -> Audio now uses a single live launcher button.
- The Audio button itself displays the current state: `VOL 50`, `VOL 75`, etc., or `MUTED`.
- Removed the separate Audio status text and `OPEN` label.
- CYD Brightness no longer has 25/50/75/100 preset buttons.
- CYD Brightness now uses only -10 / +10 controls in 10% increments from 10% through 100%.
- Web Brightness already uses the same 10%-step values, so the dropdown now always has an exact match for the authoritative device brightness.
- Legacy saved values such as 25% or 75% are normalized to the nearest 10% on boot.
- Shared brightness setters also normalize to 10% increments.

## v079 — Firmware 0.0.79-dev

- Fixed the web CONFIG Audio launcher.
- Root cause: `showAudioSettings()` still called the removed `hideWiFiSettings()` function from the old interactive Wi-Fi panel, causing a JavaScript exception before the Audio panel could open.
- Removed that stale call.
- Added an explicit `OPEN` button on the Audio CONFIG row while retaining the live volume/mute status text.
- Shared Audio state/backend behavior is unchanged.

## v078 — Firmware 0.0.78-dev

- Fixed the web shared-state refresh regression introduced when Sources and interactive Wi-Fi controls were removed from CONFIG.
- Removed stale JavaScript references to the deleted `sourceSetting` element and `updateWiFiPanel()` function; those exceptions were aborting every normal status refresh before source/list synchronization completed.
- Restored/verified the functional web CONFIG -> Audio row and live Audio panel.
- Web global header source now updates from authoritative `/api/status` on each status poll.
- Web LIST now refreshes when the CYD changes working source, filter state, working count, or overflow state.
- Web SOURCE page now refreshes its ACTIVE/CACHED/LIVE status automatically when the CYD changes the source while SOURCE is open.
- RADIO status cards are now enclosed in one full-width status panel matching the header and OPERATE panel width.

## v077 — Firmware 0.0.77-dev

- Simplified CONFIG navigation on both CYD and web.
- Removed the Sources row from CYD CONFIGURATION; source selection is already one-touch from CYD LIST via the SOURCE button.
- Removed the Sources row from web CONFIGURATION; the active source remains visible in the global header and source selection remains in the dedicated SOURCE page.
- Web Wi-Fi is now status-only to avoid the browser controlling the network/server connection it depends on.
- Removed web controls for access point start/stop, web-server start/stop, and forgetting saved Wi-Fi credentials.
- Wi-Fi/AP/server controls remain available from the CYD Wi-Fi page.
- CYD CONFIG rows shift upward after removing Sources, improving touch spacing/usability.

## v076 — Firmware 0.0.76-dev

- Added shared persisted Scan Dwell Time configuration with choices 1, 2, 5, or 10 seconds.
- Default scan dwell for a fresh install is 2 seconds.
- CYD CONFIGURATION restores the former Web Interface slot as `Scan Dwell Time`; tapping it opens a four-button selector.
- Web CONFIGURATION adds a Scan Dwell Time dropdown with the same four choices.
- CYD and web use the same persisted `scan_dwell` NVS setting and the active scan loop reads that shared value.
- CYD CONFIGURATION -> Wi-Fi now shows `SSID / IP` when connected, matching the web status presentation; AP-only mode shows `AP / IP`.
- Scan start diagnostics now report the configured dwell value.
- CYD list headers no longer say `LIST - ...`.
- SD memory list header is now `SD CARD`; POTA and SOTA list headers are simply `POTA` and `SOTA`.
- Every CYD list header now has a right-justified `SOURCE` button that jumps directly to the Sources page in one touch.

## v075 — Firmware 0.0.75-dev

- Finished the first functional web CONFIG pass.
- Removed the standalone Web Interface row from both CYD CONFIGURATION and web CONFIGURATION.
- Moved HTTP server START/STOP control into Wi-Fi.
- CYD Wi-Fi now has START/STOP ACCESS POINT, JOIN NETWORK, START/STOP WEB SERVER, AP status, and FORGET SAVED NETWORK.
- Web Wi-Fi panel now shows station state and controls access point, web server, and saved-network forget.
- Stopping the server from the browser returns the current request, then the server stops on the next loop; restart is available from the CYD Wi-Fi page.
- Web server state is runtime-only and defaults ON at boot.
- Web Brightness controls the CYD backlight and uses the existing persisted brightness setting.
- Web Audio controls the same volume, mute, RF gain, and squelch state as the CYD Audio page.
- Source and G106 controls continue to use the existing shared model.
- Touch Calibration remains CYD-only.
- About remains available from web CONFIG.
- The removed CONFIG row is intentionally free for a future function.

## v074 — Firmware 0.0.74-dev

- Began functional web CONFIG support with shared theme control.
- Web top navigation is normalized to `CONFIG`.
- CONFIG -> Theme is now an interactive six-choice selector: NBD Amber, Dark, Light, Red, Blue, Green.
- Added `/api/config/theme`; browser theme changes update the same `themeIndex_` used by the CYD and persist to NVS.
- Changing theme from the web immediately redraws the current CYD screen with the selected theme.
- `/api/status` now exposes the authoritative theme index and theme name.
- The browser applies the authoritative device theme on every status refresh, so a theme changed from the CYD is reflected by the web UI as well.
- Added matching web palettes for all six themes.
- Web panels, controls, buttons, list rows, borders, text, and wait modal now use CSS theme variables instead of fixed black/white colors where applicable.
- Other CONFIG controls remain unchanged for the next pass.

## v073 — Firmware 0.0.73-dev

- CYD RADIO top-right now shows the active LIST source before position/total, e.g. `POTA 3/17`, `SOTA 2/8`, or `SD CARD 4/12`.
- Renamed the High Contrast theme to `Dark`.
- Renamed HC Inverted to `Light`.
- Added `Red`, `Blue`, and `Green` themes, each using a black background.
- Theme set is now six choices: NBD Amber, Dark, Light, Red, Blue, Green.
- Fresh installs default to `Dark`.
- Existing persisted theme selections are preserved by keeping the original theme indexes for Amber/Dark/Light and only adding new indexes 3-5.
- Theme cycling now walks all six choices and persists the selected index as before.

## v072 — Firmware 0.0.72-dev

- Fixed repeat-fetch heap retention in both POTA and SOTA sources.
- Before a fresh network fetch, the previous source vector is now swapped with an empty vector so its backing allocation is actually returned to the ESP32 heap.
- `vector.clear()` was insufficient because it removed entries but retained capacity; after a prior 50–96 spot list that could leave a sizable heap block pinned while HTTPS and ArduinoJson needed contiguous memory.
- This specifically targets the observed behavior where POTA works after reboot but later reports `POTA RESPONSE INCOMPLETE` after switching/loading lists.
- Cached lists are still preserved while simply switching sources; storage is released only when that same source is explicitly refreshed.
- Added serial heap diagnostics before POTA/SOTA fetches showing total free heap and largest contiguous 8-bit allocation.
- No UI or source-selection semantics changed.

## v071 — Firmware 0.0.71-dev

- Applied the same HTTPS response hardening to POTA that fixed SOTA.
- POTA no longer rejects a valid JSON array solely because the received String byte count is smaller than the server-announced Content-Length.
- ArduinoJson remains the final structural validator.
- Added `Accept-Encoding: identity` to the POTA request.
- Increased POTA TLS/HTTP timeout from 12 seconds to 20 seconds.
- Updated POTA User-Agent to NBD106/0.0.71.
- All v070 CONFIG/CFG terminology and shared-source display changes are retained.

## v070 — Firmware 0.0.70-dev

- CYD OPERATE bottom-right button renamed from `SET` to `CFG`.
- Web top navigation renamed from `SET` to `CONFIG`.
- CYD settings page title renamed to `CONFIGURATION`.
- Web settings page section title renamed to `CONFIGURATION`.
- CYD CONFIGURATION -> Sources now displays the authoritative active working-list source from the shared model instead of the old hard-coded `POTA >` text.
- Source text therefore reflects changes made from either the CYD or web interface.
- No source-selection behavior or configuration controls changed in this pass.

## v069 — Firmware 0.0.69-dev

- Fixed VFO state cleanup after SOTA recall.
- `restoreActiveVfo()` now clears `activeSotaIndex_` along with permanent-memory and POTA recall state.
- This restores normal VFO A/B toggling after visiting a SOTA spot.
- The web VFO button can once again correctly show its filled active-state indicator when either VFO is active.
- Frequency and mode edits now treat SOTA recall state consistently with POTA/SD memory recall.
- `commitDisplayedToActiveVfo()` now clears SOTA recall state when an edit promotes the displayed state back into the active VFO.
- No layout or source-fetch behavior changed.

## v068 — Firmware 0.0.68-dev

- Relaxed SOTA response completeness checking: a body is now accepted when its trimmed JSON envelope begins with `[` and ends with `]`; ArduinoJson is the final validator.
- Removed the false-negative requirement that received String byte count be at least the server-announced Content-Length.
- Reduced the SOTAwatch request from 100 to 50 recent spots to reduce TLS/heap pressure while retaining ample activity for HF filtering.
- Added `Accept-Encoding: identity` to avoid compressed response bodies the ESP32 does not need to decode.
- Increased SOTA TLS/HTTP read timeout from 12 seconds to 20 seconds.
- Updated SOTA User-Agent to NBD106/0.0.68.
- Web top navigation now says `SOURCE` instead of `SOURCES` for narrow screens.
- Web RADIO frequency input and SET button now both have an explicit 50 px height, guaranteeing equal visual height.
- No CYD layout changes in this pass.

## v067 — Firmware 0.0.67-dev

- Web-only cosmetic/layout pass; CYD behavior is unchanged.
- Renamed the top navigation button from OPERATE to RADIO for better narrow-screen fit.
- The global web header now shows NBD106 on the left and the active LIST source on the right in matching brand typography.
- `SD MEMORIES` is presented compactly as `SD CARD` in that header; POTA and SOTA display directly.
- The network/IP status remains beneath the source on the right side of the global header.
- Because the global header is shared, the source indicator is now visible consistently on RADIO, LIST, SOURCES, SETTINGS, editors, and About.
- Removed the redundant smaller `SOURCE: ...` text from the LIST control box.
- The RADIO frequency SET button now matches the height of the frequency input window.
- POTA and SOTA source-control panels are mutually exclusive.
- POTA/SOTA panels automatically close after a successful fetch or cached-list selection.
- Selecting SD MEMORIES also closes any open POTA/SOTA source panel.
- Sources page layout otherwise remains unchanged.

## v066 — Firmware 0.0.66-dev

- Corrected the SOTAwatch spots endpoint from `/api/spots/100/all/all` to the established `/api/spots/100/all` form.
- Updated the SOTA User-Agent to NBD106/0.0.66.
- Added serial diagnostics for total JSON records returned by SOTAwatch.
- Added rejection counters for missing frequency, out-of-G106-range frequency, band filtering, mode filtering, and unsupported modes.
- This makes a zero-result field test diagnostic instead of ambiguous: serial output will show whether the API returned zero records or NBD106 rejected them.
- No POTA, LIST, scan, or source-page behavior changed.

## v065 — Firmware 0.0.65-dev

- Fixed the CYD SOTA navigation bug: `Screen::SotaSource` and `Screen::SotaSpots` were missing from the central `draw()` dispatcher.
- Tapping SOTA on the CYD SOURCES page now immediately renders the SOTA source controls instead of appearing frozen.
- The CYD source-list wording is aligned more closely with the web source list (`DX CLUSTER`, ACTIVE / CACHED / LIVE SPOTS).
- The wait overlay appears when FETCH ACTIVE SPOTS is actually pressed, rather than during the simple transition into the SOTA source controls.
- Added serial diagnostics after a CYD SOTA fetch showing success/failure, accepted spot count, and source status.
- No POTA/list/scan semantics changed.

## v064 — Firmware 0.0.64-dev

- Added a generic `PLEASE WAIT` overlay for blocking CYD operations.
- Wi-Fi network/AP scanning now shows `PLEASE WAIT / Scanning Wi-Fi networks...` before the blocking scan starts; the normal scan page replaces it when complete.
- POTA fetch now uses the same wait overlay and replaces it with the POTA LIST or source error page when complete.
- SOTA fetch now uses the same wait overlay and replaces it with the SOTA LIST or source error page when complete.
- Added a generic full-page web wait modal with operation-specific detail text.
- Web source-page status loads, POTA/SOTA source-panel opens, source switches, cached-list loads, LIST loads, REFRESH, POTA fetch, and SOTA fetch now visibly indicate that work is in progress.
- Wait overlays disappear automatically before navigation to the completed destination page.
- This establishes a UI rule for future blocking operations: if NBD106 is waiting on network/storage work, the operator gets an explicit wait indication instead of an apparently frozen screen.
- No source/list semantics changed.

## v063 — Firmware 0.0.63-dev

- Fixed the new SOTA source header to include `nbd_model.h`, matching the existing POTA source and the actual location of `G106Mode`.
- Removed the invalid `nbd_g106.h` include that stopped the v062 PlatformIO build.
- No functional SOTA behavior changed in this patch.
- The TFT_eSPI `TOUCH_CS pin not defined` message remains an expected warning because NBD106 uses its own XPT2046 touch path rather than TFT_eSPI's touch helpers.

## v062 — Firmware 0.0.62-dev

- Added SOTA as a real shared SOURCE using the public SOTAwatch API.
- New `SotaSource` fetches recent live spots from `https://api2.sota.org.uk/api/spots/100/all/all`.
- SOTA fetch uses the same buffered/retry JSON hardening as POTA.
- Added CYD SOURCES -> SOTA with BAND and MODE filters, FETCH ACTIVE SPOTS, cached-list reuse, and LIST - SOTA.
- Added matching web SOURCES -> SOTA controls.
- SOTA working-list entries show activator callsign, summit reference, frequency, normalized mode, tags, and comments.
- Generated tags use `#SOTA #<BAND> #<MODE>`.
- SSB is normalized to LSB below 10 MHz and USB above 10 MHz unless SOTAwatch explicitly supplies USB/LSB.
- DATA/DV/FM spots are intentionally skipped, matching the current NBD106 source policy that digital software owns CAT and the G106 workflow is HF SSB/CW/AM.
- SOTA is fully integrated with shared LIST count/position, PREV/NEXT, scanning, web scan state, source labels, and Operate identity text.
- Tapping a SOTA row tunes it and returns to OPERATE.
- Long-press LIST save from a recalled SOTA spot seeds a permanent SD memory with callsign/reference, generated tags, and comments.
- Cached POTA and SOTA lists remain available when switching sources.

## v061 — Firmware 0.0.61-dev

- Added an explicit source label at the top of every LIST view.
- CYD permanent-memory list header now reads `LIST - SD MEMORIES`.
- CYD POTA spot list header now reads `LIST - POTA`.
- Web LIST page now shows `SOURCE: <active source>` beside the LIST heading.
- The web source label is driven by the shared device `workingSource` state, so future sources such as DX CLUSTER or SOTA will appear there automatically once implemented.
- No source-selection or list behavior changed in this pass.

## v060 — Firmware 0.0.60-dev

- Changed the user-facing navigation term from `MEM` to `LIST` where it represents the current working list.
- CYD OPERATE bottom button is now LIST; the list screen header is now LIST.
- Web top navigation and list page now use LIST terminology.
- Web OPERATE status uses LIST instead of MEM when a permanent-memory entry is recalled.
- Permanent storage/source terminology remains `SD MEMORIES`; the underlying memory database/API/file names are intentionally unchanged.
- Wired the web SOURCES page to the same device-owned source state as the CYD.
- SD MEMORIES can now be selected from the browser and immediately becomes the shared working-list source.
- Web POTA source controls now expose the same BAND and MODE filters as the CYD.
- Browser can FETCH ACTIVE SPOTS using the hardened v058 POTA fetch path.
- A valid cached POTA grab can be re-selected without fetching again.
- Source status shows ACTIVE / CACHED / LIVE SPOTS consistently.
- Selecting/fetching a source updates the shared LIST and then opens the web LIST page.
- DX CLUSTER and SOTA remain planned placeholders.
- Conceptual UI model is now explicit: Source fills the LIST; Operate walks the LIST.

## v059 — Firmware 0.0.59-dev

- Corrected web OPERATE VFO state indication: VFO A/B is filled only when the device is actually in VFO context.
- Recalled permanent memories and POTA spots now both unfill the web VFO button, matching the CYD.
- Added authoritative `vfoContextActive` to `/api/status` rather than inferring VFO state in JavaScript.
- Web `<<` and `>>` are now true scan toggles.
- Pressing a scan button starts that direction and leaves the button filled while scan is active.
- Pressing the same filled scan button again stops scan and clears the filled state.
- Pressing the opposite scan button changes scan direction and transfers the filled state.
- Pressing `<`, VFO, or `>` stops any active scan before performing that button's normal action.
- `<` and `>` remain momentary controls and are never used as state indicators.
- The row now has three meaningful state indicators: `<<`, VFO A/B, and `>>`.

## v058 — Firmware 0.0.58-dev

- Hardened the POTA HTTPS fetch after field reports of ArduinoJson `IncompleteInput`.
- The POTA response is now fully buffered before JSON parsing instead of parsing directly from the live TLS stream.
- The body is checked for a complete JSON-array envelope and, when Content-Length is available, against the announced response size.
- A visibly truncated response is retried once with a fresh TLS/HTTP connection.
- Added serial diagnostics showing announced and received POTA response lengths.
- Added a distinct `POTA RESPONSE INCOMPLETE` status when both attempts return truncated bodies.
- Updated the POTA User-Agent to `NBD106/0.0.58`.
- POTA filtering/normalization and the v057 shared working-list behavior are otherwise unchanged.

## v057 — Firmware 0.0.57-dev

- Fixed a source/state split in the web UI: the browser MEM page now displays the actual device working list instead of always rendering the full SD database.
- Added `/api/working`, a source-aware working-list endpoint.
- When SD MEMORIES is active, `/api/working` returns the current filtered memory list in working-list order.
- When POTA is active, `/api/working` returns the current cached POTA scratch list in the same order used by CYD PREV/NEXT.
- Fixed `/api/status workingCount` so POTA reports the POTA-list size rather than the SD working-memory vector size.
- Web OPERATE position/size therefore now agrees with the CYD during POTA operation.
- Opening web MEM after a CYD POTA grab now shows those POTA spots, not permanent SD memories.
- Tapping a POTA row in web MEM tunes that spot and returns to OPERATE, matching the CYD POTA-list behavior.
- SD memory rows still open the enhanced permanent-memory editor.
- Tag cloud / AND-OR / NEW controls are hidden while POTA is the active working source because those controls apply to the permanent SD-memory database.
- The full SD database remains available internally for tag-cloud construction and permanent-memory editing; it is no longer confused with the current working list.

## v056 — Firmware 0.0.56-dev

- Added the CYD OPERATE identity text to web OPERATE between the mode strip and working-list controls.
- Web now shows the same first line as the CYD: memory name, POTA activator/reference, or current VFO label.
- Web now shows the same second line as the CYD: memory/POTA tags or `Working frequency` for a plain VFO.
- The two strings come from shared `NbdUi` helpers, so the browser does not independently reconstruct or guess the displayed identity.
- `/api/status` now exposes `operateLine1` and `operateLine2`.
- No unrelated cosmetic changes included.

## v055 — Firmware 0.0.55-dev

- Corrected the v054 interface placement: the CYD control layout is restored to the proven v053 arrangement.
- CYD OPERATE keeps the new working-list `position/size` indicator in the upper-right.
- CYD PREV/NEXT are again normal step buttons with long-press backward/forward scan.
- CYD bottom row is restored to MEM / KEY / SET, including long-press MEM editing behavior.
- Web OPERATE now has the requested dedicated five-button working-list row: `<<`, `<`, VFO, `>`, `>>`.
- Web `<<` / `>>` start scan; `<` / `>` perform one normal shared-list step.
- Web OPERATE now displays the same working-list `position/size` status, including scan direction while scanning.
- Added `/api/radio/scan` using the same device-owned scan state as the CYD.
- No unrelated cosmetic cleanup included.

## v054 — Firmware 0.0.54-dev

- CYD OPERATE now shows the current working-list position and size in the top-right as `position/size`.
- The count follows the actual shared working source: filtered SD memories or the active POTA scratch list.
- While scanning, the same header indicator gains `<<` or `>>` so direction and list position remain visible together.
- Replaced the CYD OPERATE navigation row with five dedicated controls: `<<`, `<`, VFO, `>`, `>>`.
- `<<` and `>>` start backward/forward scan immediately.
- `<` and `>` always perform one normal working-list step.
- Removed the redundant bottom-row MEM button from OPERATE.
- KEY and SET now share the full bottom row as two larger buttons.
- The compact VFO button displays `A` or `B`; its filled state still indicates true VFO context.
- No broader cosmetic cleanup included.

## v053 — Firmware 0.0.53-dev

- Added PREV and NEXT controls to the web OPERATE page.
- Web PREV/NEXT step the same shared current working list used by the CYD, including the active SD-memory tag filter or POTA source.
- Added long-press SCAN to the CYD PREV/NEXT buttons: hold PREV to scan backward or NEXT to scan forward.
- Scan advances immediately, then dwells 1.5 seconds per working-list entry.
- Scan uses the current working source and current filter rather than constructing a separate scan list.
- Any subsequent touchscreen action stops scan and is consumed as the stop command.
- Browser state-changing controls also stop an active scan before taking control.
- CYD OPERATE shows `< SCAN` or `SCAN >` in the upper-right while scanning.
- `/api/status` now exposes scan active/direction state.
- No cosmetic cleanup beyond the scan-state indicator.

## v052 — Firmware 0.0.52-dev

- Added TUNE to the web memory editor as the explicit browser equivalent of CYD double-tap recall.
- TUNE resolves the stable memory ID, then calls the same `loadMemory()` path used by the touchscreen.
- Recalling from the browser therefore sets the memory frequency and mode, updates shared active-memory/cursor state, sends the same CAT commands, and returns the NBD106 to OPERATE.
- Browser returns to its OPERATE page immediately after a successful TUNE.
- Existing tag selections and AND/OR filter remain intact; tuning does not clear the shared filter.
- TUNE is hidden for a brand-new unsaved memory because it has no database identity yet.
- No cosmetic changes included.

## v051 — Firmware 0.0.51-dev

- Unified the memory tag filter into device-owned working-list state shared by the CYD and browser.
- Browser tag selections now POST to the NBD106; they immediately rebuild the same `workingMemories_` list used by the touchscreen and PREV/NEXT.
- Browser AND/OR changes now change the CYD's actual `tagFilterOr_` state rather than a JavaScript-only copy.
- CYD tag selections and AND/OR changes are returned in `/api/status`; the browser adopts them automatically on its normal status poll.
- `/api/status` now exposes the active working source, selected tags, filter logic, working-list count, overflow state, and current working-list position.
- Applying a browser memory filter deliberately selects SD MEMORIES as the working source, matching the meaning of filtering the permanent memory database.
- Tag normalization is shared semantically: optional `#`, uppercase comparison, comma/semicolon/space separators, and unique active tags.
- No cosmetic cleanup included; this pass is strictly state synchronization.

## v050 — Firmware 0.0.50-dev

- Added live radio control to the web OPERATE page using the same NBD106 state/controller paths as the CYD.
- Added direct frequency entry with SET/Enter handling and CYD-style shorthand parsing.
- Added the six G106 mode buttons: LSB, USB, LSB-D, USB-D, AM, and CW.
- Added the same single VFO A/B button behavior used by the touchscreen; recalled-memory context remains visible through the VFO indicator.
- Added web API endpoints for frequency, mode, VFO toggle/return, CAT link enable, and manual synchronization.
- SET -> G106 Connection now exposes the shared CAT link state and SYNC NOW control.
- Browser CAT writes still obey the controller's link-enabled safety state; with the link off, frames are generated/logged but not written to the radio.
- Left v049 cosmetic issues untouched for the later consolidated polish pass.

## v049 — Firmware 0.0.49-dev

- Reworked the web UI to mirror the CYD navigation and interaction model instead of presenting every memory as an always-open editor.
- Web navigation now uses OPERATE / MEM / SOURCES / SET with a matching About flow and CYD terminology.
- Memory browser shows a compact, frequency-ordered list; tapping a memory opens the enhanced editor.
- NEW opens a separate editor with explicit SAVE / CANCEL, so an unfinished new memory can be abandoned cleanly.
- Added a CYD-style compact tag cloud generated from the SD memory database.
- Added the same AND / OR tag-filter semantics as the CYD; CLEAR resets the filter.
- Memory editor retains the browser advantage of full-size name, frequency, mode, tags, and notes fields.
- Settings and Sources pages now follow the same visual/flow vocabulary as the CYD; controls not yet exposed remotely are clearly identified rather than inventing a separate web-only settings model.

## v048 — Firmware 0.0.48-dev

- Added the first embedded NBD106 web interface on HTTP port 80.
- Web UI uses the same high-contrast boxed visual language as the CYD and responsively collapses from desktop/tablet layouts to a single-column phone layout.
- Added live read-only status boxes for frequency, mode, active VFO, and G106 connection state.
- Added a vertically scrolling browser memory editor backed directly by the same `/nbd106/memories.json` store used by the touchscreen.
- Browser memory list is always frequency sorted and supports client-side search/filtering.
- Added web memory create, edit/save, and delete operations for frequency, mode, name, tags, and notes; frequency uniqueness and transactional SD persistence remain enforced by `MemoryStore`.
- Added JSON endpoints for status and memory CRUD as the first shared web API surface.
- Settings -> Web Interface now shows the reachable station/AP address instead of a placeholder page.
- Live CAT/radio writes are intentionally not exposed through the browser in this first pass.

## v047 — Firmware 0.0.47-dev

- Added dual persistence for station Wi-Fi credentials. NVS remains primary and `/nbd106/wifi.json` on the SD card is the durable backup.
- On boot, an empty NVS Wi-Fi configuration is automatically restored from the SD backup and written back to NVS.
- Existing NVS credentials are mirrored to SD automatically when the backup is missing or stale.
- Forget Saved Network now removes both NVS credentials and SD backup files.
- Wi-Fi SD writes use a temp/backup/rename sequence to reduce corruption risk.

## v046 — Firmware 0.0.46-dev

- Added a four-second boot splash using the existing About-screen content without the About header/back row.
- Wired Settings -> Brightness to the CYD backlight using PWM; brightness is adjustable from 10-100%, includes 25/50/75/100 presets, and persists in NVS.
- Upgraded the reusable onscreen text editor to support a true insertion cursor instead of end-only editing.
- Tapping the text input line now moves the cursor to the nearest visible character boundary.
- Added explicit left/right cursor keys to the onscreen keyboard for fine positioning.
- Character and SPACE input insert at the cursor; backspace deletes the character immediately before it.
- Long text fields scroll horizontally as needed to keep the insertion cursor visible.
- Cursor-aware editing applies to memory names, memory tags, and Wi-Fi password entry.

## v045 — Firmware 0.0.45-dev

- Added **SD MEMORIES** as an explicit working-list source on Settings -> Sources.
- Selecting SD MEMORIES switches PREV/NEXT and MEM browsing back to the persistent microSD memory database.
- Existing memory tag filters and AND/OR mode are preserved when returning from a transient source.
- The most recent POTA pull remains cached when switching to SD MEMORIES; returning to POTA does not require an immediate refetch.
- Sources page now shows ACTIVE / CACHED / LOAD state for SD memories and POTA.
- DX Cluster and SOTA remain planned source slots.

## v044 — Firmware 0.0.44-dev

- Keep the most recently loaded POTA pull as the active working list.
- Short-press MEM reopens the active POTA list instead of forcing the SD memory database.
- PREV/NEXT on Operate now redraw after stepping through POTA spots.
- Loading a POTA spot explicitly preserves POTA as the working source; loading a permanent memory switches back to the SD memory source.
- Bumped POTA HTTP User-Agent revision.

## v043 — Firmware 0.0.43-dev

- Added Settings > Sources with POTA as the first live external working-list source.
- Fetches active activator spots from the official `https://api.pota.app/spot/activator` endpoint over the configured Wi-Fi connection.
- POTA source filters: band (ALL/160M/80M/60M/40M/30M/20M/17M/15M/12M/10M) and operator-driven mode (ALL/SSB/CW/AM). Digital/FM spots are intentionally excluded from the NBD106 POTA working list.
- Normalizes POTA SSB to G106 LSB below 10 MHz, except 60M which uses USB; higher-band SSB becomes USB.
- Auto-generates transient tags such as `#POTA #20M #USB`, `#POTA #40M #LSB`, and `#POTA #40M #CW`.
- POTA spots are sorted ascending by frequency and become a transient PREV/NEXT working list.
- Spot notes preserve POTA comments and derive a `Last heard Xm ago` value from the feed expiry data.
- Selecting a POTA spot tunes frequency/mode without overwriting the active VFO; the VFO indicator remains unfilled until the spot is edited or the VFO button is pressed.
- Long-press MEM on a transient POTA spot pre-fills a new permanent memory with activator/park name, generated tags, and POTA notes. Existing same-frequency memories still open in the editor instead of being duplicated.
- POTA working list is bounded at 96 entries; an over-limit result is rejected with a filter-more message rather than silently truncating it.

## v042 — Firmware 0.0.42-dev

- Hardened SD memory-database startup so existing user data is never replaced merely because parsing/opening fails.
- Defaults are created automatically only when neither `memories.json` nor a recovery backup exists.
- A valid `memories.bak` is recovered automatically if the primary is invalid or missing after an interrupted transactional save.
- Invalid primary files are preserved as `memories.bad`, `memories.bad1`, etc. before a backup is restored.
- If neither primary nor backup is usable, NBD106 boots with RAM defaults but leaves all SD database files untouched and logs `MEMORY DB ERROR`.
- Successful saves now retain the previous known-good database as `memories.bak` instead of deleting the backup immediately.

## v041 — Firmware 0.0.41-dev

- Moved the tag-filter AND/OR toggle into the top header row, opposite Back.
- Changed the header Back arrow into a bordered button throughout the UI.
- Rebalanced tag-filter CLEAR/APPLY/PREV/NEXT controls after moving AND/OR.

## v040 — Firmware 0.0.40-dev

- Tag picker now uses natural sorted order with number-leading tags first, then alphabetic tags.
- Number-leading tags use their numeric prefix for ordering so common band tags stay grouped together.
- Tag buttons are packed left-to-right like words and wrap to additional lines as needed.
- Tag pagination is based on actual packed layout; PREV/NEXT controls only appear when more than one page is required.
- Added an AND/OR toggle at the upper-right of the tag-filter screen.
- AND remains the default: every selected tag must match.
- OR mode matches a memory when any selected tag matches.
- Working-memory results remain frequency sorted after either filter mode is applied.

## v039 — Firmware 0.0.39-dev

- Memory working lists are now always sorted in ascending frequency order.
- The same ordering applies with no tag filter or with any AND-tag filter active.
- PREV/NEXT and the memory browser consume the same sorted working list.
- SD database record order and stable memory IDs remain unchanged.
- Establishes the ordering rule future transient sources such as POTA/DX lists should follow.

## v038 — Firmware 0.0.38-dev

- Added a blinking insertion cursor to reusable on-screen-keyboard text fields.
- Cursor is shown for memory name/tag editing and Wi-Fi password entry.
- Long text remains tail-visible; the cursor tracks the actual insertion point so spaces are visible as gaps before the cursor.

## v037 — Firmware 0.0.37-dev

- Suppress harmless ESP32 VFS errors during transactional memory saves by checking whether temporary/backup files exist before removing them.
- Consolidate release notes into this single cumulative `CHANGELOG.md`; remove per-version changelog text files from release packages.
- No changes to memory editor behavior, filters, touch, Wi-Fi, VFO, CAT, or themes.

## v036 — Firmware 0.0.36-dev

- Fix memory editor NAME/TAGS commit when leaving the OSK via Back as well as OK.
- Add memory edit/save serial diagnostics.

## v035 — Firmware 0.0.35-dev

- Adds first touchscreen Memory Manager on top of the SD-backed memory store.
- MEM short press still opens the memory browser.
- MEM long press opens the current frequency in the editor; if the frequency already exists, the existing record is edited instead of creating a duplicate.
- Frequency is globally unique in the memory database. Duplicate-frequency append/update attempts are rejected.
- Memory editor supports name, tags, and mode, plus SAVE/DELETE.
- Name/tag editing reuses the existing onscreen keyboard.
- Adds first-class tag filters with AND semantics: every selected tag must be present.
- PREV/NEXT now walk the current filtered working list, not the raw database order.
- No active tags means all memories are eligible.
- Memory browser adds paging and tag-filter controls; channel numbers/banks remain absent by design.
- Working list is bounded at 96 records. If a filter (including ALL) exceeds that safe touchscreen working-set size, no arbitrary partial list is shown; the UI displays red: MEM LIMIT REACHED / APPLY TAGS.
- Long-press MEM frequency lookup bypasses the working-list filter so an existing memory can still be found and edited when the browse list is over limit.
- Existing memory detail screen now offers RECALL and EDIT.
- SD/touch SPI ownership fix from v034 remains unchanged.

## v033 — Firmware 0.0.33-dev

- Replaces the untested v032 NVS memory database with SD-card-backed storage before any UI is built on it.
- Canonical memory database is `/nbd106/memories.json` on the CYD microSD card.
- Uses the CYD built-in SD socket on VSPI pins SCLK=18, MISO=19, MOSI=23, CS=5.
- Removes the arbitrary 32-memory ceiling; records are held in a dynamic vector and the practical limit is now available RAM/card capacity rather than the schema.
- Adds ArduinoJson and a versioned JSON schema with stable record IDs and next-ID tracking.
- First boot with a writable card creates `/nbd106` and writes the four existing FT8/SSTV/WWV defaults automatically.
- Saves use temp + backup + rename replacement so a failed write/rename can preserve the previous database.
- If no SD card is available, NBD106 still boots with the four defaults in RAM and logs that memory changes are non-persistent.
- NVS remains reserved for small device configuration such as theme, Wi-Fi, and touch calibration.
- No touchscreen memory-manager UI yet; existing memory recall/detail/PREV/NEXT behavior remains unchanged.

## v032 — Firmware 0.0.32-dev

- Moves radio memories out of NbdUi and into a dedicated persistent MemoryStore shared-model layer.
- Adds a versioned NVS memory database (`nbd-mem`) with stable record IDs and capacity for 32 memories.
- Memory records now own their name/tags/notes text instead of pointing at UI-owned string literals, making them safe to persist and edit.
- Adds store operations for append, update, delete, reorder, save, and restore defaults; these are the common primitives for the upcoming touchscreen Memory Manager and web UI.
- The four existing FT8/SSTV/WWV entries become first-boot database defaults and are saved automatically.
- Existing memory recall/detail/PREV/NEXT behavior is intentionally unchanged.
- No CAT, VFO, touch, Wi-Fi, keypad, or theme behavior changes from v031.

## v031 — Firmware 0.0.31-dev

- Wi-Fi password entry is now shown in clear text so typing mistakes are visible on the small touchscreen.
- Access-point network is explicitly configured as 10.10.10.10/24 instead of the ESP32 default 192.168.4.1.
- Running AP status is rendered as two clean lines: ACCESS POINT - OPEN, then SSID + IP address.
- No changes to station reconnect, scan/picker, VFO, memory, CAT, touch, or theme behavior.

## v030 — Firmware 0.0.30-dev

- Adds working Wi-Fi settings instead of the previous placeholder.
- Settings -> Wi-Fi now provides manually started/stopped NBD106 access-point mode.
- AP SSID is NBD106-XXXXXX derived from the ESP32 hardware ID; AP is open and never auto-starts.
- Adds station-mode network scanning with a four-row paged SSID picker, RSSI, and OPEN/LOCK status.
- Adds a reusable custom on-screen keyboard with lower/upper alpha, two symbol pages, space, clear, backspace, and JOIN.
- Secured networks prompt for a password; open networks connect immediately.
- Station SSID/password are stored in NVS and automatically retried at boot.
- Wi-Fi page shows station connection/IP/RSSI and current AP status/IP.
- Adds FORGET SAVED NETWORK.
- About page now reads Mark Zimmerman, N5NBD.
- Web Interface remains a placeholder; CAT/VFO/memory/touch/theme behavior is unchanged from v029.

## v029 — Firmware 0.0.29-dev

- VFO A/B button fill now reflects actual VFO context.
- Recalling a memory immediately leaves the VFO button outlined/unfilled.
- Pressing VFO A/B restores the active VFO and fills the button again.
- Editing a recalled memory via tuning/keypad/mode promotes it into the active VFO and fills the button again.
- No changes to CAT, touch mapping, themes, or memory storage behavior.

## v027 — Firmware 0.0.27-dev

- Direct frequency entry now previews the current frequency but clears automatically on the first edit key instead of appending to it.
- Undelimited numeric entry is positional from the 10 MHz decade across the fixed 00.000.000 field; omitted lower digits are zero-filled on SET. Example: 07074 -> 07.074.000 -> 7,074,000 Hz.
- Decimal/grouped entry remains optional and accepts MHz.kHz.Hz notation, including 7.074 and 7.074.000 as the same 7,074,000 Hz frequency.
- Partial grouped fields are right-padded to their 3-digit decade: 7.07 -> 7.070 MHz.
- No changes to touch calibration, tuning wheels, themes, memories, VFO A/B, or CAT behavior from v026.

## v026 — Firmware 0.0.26-dev

- Settings -> Theme is now live: tap the Theme row to cycle among NBD Amber, High Contrast, and HC Inverted.
- Added a strict black/white/gray high-contrast theme for the small CYD display.
- Added an inverted white/black/gray high-contrast theme.
- Both monochrome themes also make the error color monochrome so no amber/red color leaks through.
- Theme selection is persisted in NVS and restored on boot.
- No changes to VFO, memory, CAT, touch mapping, or tuning-wheel behavior from v025.

## v025 — Firmware 0.0.25-dev

- Fix VfoState construction for the project's C++ standard by adding an explicit constructor.
- Remove duplicate NbdUi::openMemory(int) declaration that prevented compilation.
- No behavioral changes from v024.

## v024 — Firmware 0.0.24-dev

- Adds explicit independent VFO A and VFO B working state (frequency + mode).
- Adds one large center VFO button on Operate. While viewing an untouched recalled memory it returns to the previously active VFO; while already in VFO context it toggles A/B.
- Uses the G106 0x07 / 0x00 and 0x01 commands to select the real radio VFO when A/B is toggled.
- Memory recall no longer destroys the saved NBD VFO state.
- First frequency or mode edit after memory recall copies that recalled state into whichever VFO was active, then continues as normal VFO tuning.
- PREV/NEXT memory browsing now follows a dedicated memory cursor instead of depending on active VFO/memory state.
- Separates G106 frequency/mode revision counters so a mode reply cannot accidentally reuse stale cached frequency during memory recall.
- Fixes the literal \n in the [tune-ui] diagnostic message.
- Keeps v023 hard-coded touch mapping and calibration repair unchanged.

## v023 — Firmware 0.0.23-dev

- Hard-code known-good CYD touch baseline: X 418..3722, Y 243..3742, swap=0, invX=0, invY=1.
- One-time migration replaces calibration saved by the old broken solver.
- Keep Touch Calibration as an optional Settings tool.
- Fix calibration target math: inset targets are now solved against their actual screen coordinates and extrapolated to the physical display corners.
- No CAT, tuning-wheel, layout, or theme behavior changes.
- NBD106 CHANGELOG

## v022 — Firmware 0.0.22-dev

- Expanded FrequencyWheel touch hit areas from tiny arrow bands to the full upper/lower wheel regions.
- Retained a narrow center band so tapping the middle of the frequency bank can still open direct entry.
- Removed legacy hard-coded 0xB200 spinner/mode accent.
- Changed theme primaryDim to 0xF300 and routed wheel/mode idle accents through the theme token.

## v021 — Firmware 0.0.21-dev

- Refactored the Operate-screen tuning bank into one reusable FrequencyWheel control.
- Eight identical wheel instances are assigned fixed decade steps: 10 MHz, 1 MHz, 100 kHz, 10 kHz, 1 kHz, 100 Hz, 10 Hz, 1 Hz.
- Each control owns its own hit testing and rendering; the UI only applies the selected wheel's signed step to the shared frequency.
- Existing immediate local preview and G106 set-frequency path are retained.

## v020 — Firmware 0.0.20-dev

- Corrected remaining green cast visible on the physical CYD.
- Changed textDim from 0xCC60 to 0xF300.
- Changed primaryDim from 0xA200 to 0xB200 so row separators no longer appear green.
- No CAT, synchronization, touch, layout, or primary-amber changes.

## v019 — Firmware 0.0.19-dev

- Corrects the cyan/greenish cast still visible in secondary/dim text on the development CYD.
- Changes only the shared textDim token to a brighter warm amber (RGB565 0xCC60).
- Primary amber, red error color, control fills, CAT behavior, and v018 synchronization logic are unchanged.

## v018 — Firmware 0.0.18-dev

- Replaces the Settings -> G106 Connection placeholder with a working control screen.
- Hardware CAT writes remain OFF at boot and can now be enabled directly from the touchscreen.
- Adds manual SYNC NOW for authoritative G106 frequency and mode reads.
- Adds low-rate automatic selected-VFO synchronization while the hardware link is enabled.
- Automatic sync alternates frequency and mode queries every 1.2 seconds.
- Does not poll the S-meter or unrelated radio state.
- Adds touchscreen CAT frame-log toggle.
- Adds `g106 sync` to the USB diagnostic console.
- Disabling the hardware link immediately clears the displayed G106-connected state.

## v017 — Firmware 0.0.17-dev

- Adds the first real G106-only CAT/CI-V implementation.
- No generic radio abstraction and no support for other radios.
- Implements G106 selected-VFO frequency command 0x25.
- Implements G106 selected-VFO mode/data command 0x26.
- Implements the G106 five-byte packed-BCD frequency format.
- Implements exactly six modes: LSB, LSB-D, USB, USB-D, AM, CW.
- Adds G106 frequency/mode reply parser plus ACK/NAK recognition.
- Adds USB serial diagnostic console for PlatformIO monitor or PuTTY.
- Adds `g106 rxhex` to inject fake G106 replies through the real parser.
- Adds `g106 txhex` for later raw-radio testing.
- CAT frame logging is on by default.
- Actual Serial2 radio writes are SAFE/OFF until `g106 link on`.
- Touch frequency arrows, keypad SET, memory LOAD and mode strip now generate real G106 frames.
- Injected/real confirmed G106 replies update displayed frequency/mode.
- No automatic polling yet; manual query commands are used until hardware integration.

## v016 — Firmware 0.0.16-dev

- Removes the green/chartreuse cast from the NBD Amber theme.
- Secondary/dim text now uses a deeper warm amber.
- Spinner inactive arrows/boxes now use a deep true amber.
- Widens the fixed frequency bank from 224 px to 236 px.
- Adds the extra width around the two decimal separators rather than enlarging digits.
- Frequency bank now visually spans almost the same width as the full mode selector.

## v015 — Firmware 0.0.15-dev

- Operate frequency bank is now fixed-width and zero-prefilled as 00.000.000.
- Frequencies below 10 MHz no longer shift the digit/thumbwheel columns.
- Replaces the single centered mode label with a full-width six-button mode strip.
- Mode order is exactly: LSB | LSB-D | USB | USB-D | AM | CW.
- Active mode is filled amber with black text; inactive modes use faint amber borders.
- Mode changes are now one tap directly from the Operate screen.
- Separate Mode screen remains available in the code for now.
- No G106 CAT command is sent yet; mode and frequency changes are still local UI state.

## v014 — Firmware 0.0.14-dev

- Enlarges the Operate frequency bank with a custom embedded digit-only bitmap face.
- Maximum-format 29.999.999 uses about 224 px, leaving a small side margin.
- Keeps all eight numeric positions including the 1 Hz digit.
- Adds faint rounded thumbwheel-style boxes around each numeric control.
- Pulls up/down arrows closer to each digit.
- Changes inactive arrow/box color to a darker true amber to avoid the green cast on this panel.
- Separators remain outside the switch boxes.
- Other screens retain FreeMonoBold18pt for now.

## v013 — Firmware 0.0.13-dev

- Adds skeuomorphic per-digit frequency tuning controls to the Operate screen.
- Every numeric digit has a dim amber up triangle and down triangle.
- Separators remain non-interactive.
- Tapping an arrow changes the local displayed frequency by that digit's place value.
- A touched digit column briefly flashes amber with black text as tactile-style feedback.
- Tapping the center frequency area still opens the direct-entry keypad.
- Per-digit changes are UI-only for now; no G106 CAT command is sent yet.
- FreeMonoBold18pt remains the frequency typeface.

## v012 — Firmware 0.0.12-dev

- Fixes v0.0.11 compile failure.
- LOAD_GFXFF already causes TFT_eSPI/gfxfont.h to include FreeMonoBold18pt7b.
- Removes the redundant explicit FreeMonoBold18pt7b header include.
- Frequency typography remains FreeMonoBold18pt.

## v011 — Firmware 0.0.11-dev

- Replaces the oversized TFT_eSPI built-in font 6 frequency readout with FreeMonoBold18pt7b.
- Enables LOAD_GFXFF in the project configuration.
- Frequency remains heavy and monospaced, but is sized between built-in font 4 and font 6.
- Applies the same frequency font to Operate, Frequency Entry, and Memory Detail.
- Keeps all v0.0.9 touch-calibration recovery behavior unchanged.

## v010 — Firmware 0.0.10-dev

- Enlarges the primary frequency readout from TFT_eSPI font 4 to font 6.
- Gives the frequency more vertical space on Operate.
- Makes the Operate/Memory Detail mode label modestly smaller to preserve hierarchy.
- Uses the larger frequency treatment on Operate, Frequency Entry, and Memory Detail.
- Keeps touch calibration behavior from v0.0.9 unchanged.

## v009 — Firmware 0.0.9-dev

- Recovery build for bad saved touch calibration.
- Removes per-version FIX text files; all update notes now live here.
- Calibration now enforces release/settle before accepting the next point.
- Adds boot-time calibration reset using the CYD BOOT button.
- v009 forcibly clears touch calibration once at startup to recover from bad v008 NVS data.
- Display baseline unchanged: ILI9341_2_DRIVER, rotation 2, inversion ON, BGR order.

## v008 — Firmware 0.0.8-dev

- Added four-corner touch calibration and NVS persistence.
- Added Settings -> Touch Calibration.
- Problem found: a single physical touch could be counted twice, and a bad calibration persisted across firmware uploads because NVS was preserved.

## v007 — Firmware 0.0.7-dev

- Locked development CYD to ILI9341_2_DRIVER, rotation 2, inversion ON, BGR order.

## v006 — Firmware 0.0.6-dev

- Diagnostic test of ILI9341_2_DRIVER and all rotations.

## v005 — Firmware 0.0.5-dev

- Attempted geometry correction; ineffective because TFT_eSPI ILI9341 geometry is fixed internally.

## v004 — Firmware 0.0.4-dev

- Locked initial display rotation/color baseline.

## v003 — Firmware 0.0.3-dev

- Added rotation/color diagnostic sweep.

## v002 — Firmware 0.0.2-dev

- Replaced incompatible external XPT2046 library with direct touch SPI driver.

## v001 — Firmware 0.0.1-dev

- Initial portrait NBD106 UI bootstrap.

