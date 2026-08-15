# MemPuck Frequency Packs

Frequency packs make it possible to add useful collections of frequencies without hand-entering every memory.

Pack tools live at:

**SRC → FREQUENCY PACKS**

# Available tools

## COPY AI PROMPT

Copies a tested prompt describing the MemPuck JSON format.

The prompt asks the AI to create a downloadable file named:

```text
mempuck_frequency_pack.json
```

The format is vendor-neutral.

During development, downloadable/file-generation behavior was tested with multiple consumer AI services. ChatGPT is the recommended/tested workflow; other assistants may work, but file-creation capability and friction vary.

## DOWNLOAD TEMPLATE

Downloads a schema-3 JSON template directly from the MemPuck.

Use this when manually building a pack or when an AI/tool needs a concrete example.

## EXPORT CURRENT

Exports the current permanent SD memory database.

Unlike frequency-pack import, export preserves your actual local FAV and SKIP settings.

# Current schema

Example:

```json
{
  "schema": 3,
  "packName": "Example Pack",
  "nextId": 2,
  "memories": [
    {
      "id": 1,
      "frequencyHz": 7074000,
      "mode": "USB-D",
      "name": "Example memory",
      "tags": "#EXAMPLE #40M",
      "notes": "",
      "favorite": false,
      "skip": false
    }
  ]
}
```

## Supported modes

```text
LSB
LSB-D
USB
USB-D
AM
CW
CWR
NFM
```

## Frequency range

For the current G106 HF control path:

```text
550000 through 30000000 Hz inclusive
```

`frequencyHz` must be an integer number of Hz.

# Import behavior

## APPEND

APPEND:

- keeps the existing database;
- adds frequencies that are not already present;
- skips duplicate frequencies;
- assigns clean local IDs;
- rebuilds the working list.

## REPLACE

REPLACE:

- replaces the permanent SD memory database with the unique valid frequencies from the uploaded pack;
- skips duplicate frequencies inside the pack;
- assigns clean local IDs.

Always export a backup before using REPLACE on a database you care about.

# FAV and SKIP are local state

MemPuck intentionally ignores imported `favorite` and `skip` values.

Every newly imported memory starts with:

```text
FAV  = OFF
SKIP = OFF
```

This prevents an AI or third-party pack author from deciding what *you* should favorite or causing a valid pack to silently disappear from scans.

Existing local memories retained during APPEND keep their current flags.

# Compatibility/tolerance

The importer is intentionally more tolerant than the permanent database reader.

It can accept legacy MemPuck-style packs without an explicit top-level schema when their structure can be inferred safely.

AI bookkeeping is also normalized:

- imported IDs are not trusted as local IDs;
- `nextId` is not trusted as local database state;
- duplicate frequencies are skipped rather than failing the entire pack.

The client previews a selected pack before enabling import and reports:

- pack name;
- schema/inferred schema;
- entry count;
- duplicate frequencies that will be skipped.

# Limits

The current client enforces:

```text
Maximum memories: 512
Maximum upload size: 256 KiB
```

# Building a useful pack

Good pack content includes:

- accurate frequency;
- correct mode;
- short recognizable name;
- useful `#TAGS`;
- concise notes.

Do not use FAV/SKIP to encode what kind of frequency something is. Tags belong in `tags`; local operating preferences belong in FAV/SKIP.

# AI workflow

1. Open **SRC → FREQUENCY PACKS**.
2. Press **COPY AI PROMPT**.
3. Paste the prompt into the AI assistant.
4. Replace the request line with what you want, for example:
   - “US Coast Guard weather fax frequencies”
   - “40 meter digital calling frequencies”
   - “US shortwave broadcasters”
5. Download the resulting `.json` file.
6. Return to MemPuck.
7. Select the file.
8. Review the preview.
9. Choose APPEND or REPLACE.

If an AI cannot create a downloadable file, the copied prompt includes a raw-JSON fallback. Save that JSON as a `.json` file before import.
