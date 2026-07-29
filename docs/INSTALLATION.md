# Installation

## Requirements

- Supported ESP32-S3 3.5-inch CYD controller
- Formatted microSD card
- Correctly wired CAT cable for the selected radio
- PlatformIO and the repository toolchain
- USB connection for build and upload

## Existing repository

The established development repository may remain at:

```text
/shared/repos/nbd106
```

The path is retained for 1.0 so a branding change cannot disturb the validated build or user data. Public release archives use the MemPuck name.

## Apply this release package

Unpack the release installer and run:

```bash
./install.sh
```

The installer defaults to `/shared/repos/nbd106`. To use another checkout:

```bash
./install.sh /path/to/repository
```

It preflights the core v114 files before changing them, creates timestamped backups under `.install-backups`, installs the release documentation and logo, and performs a narrow public-branding sweep on remaining source files. It deliberately does not rename internal namespaces, NVS keys, or `/nbd106` SD paths.

## Build and upload

From the repository root, use the PlatformIO environment already defined by the project. A typical build is:

```bash
pio run -e cyd_35
pio run -e cyd_35 -t upload
```

## First boot

1. Insert the SD card before power-up.
2. Connect the CAT cable to the controller and radio.
3. Power the radio and controller.
4. Confirm the MemPuck splash and firmware `1.0.0 Turken`.
5. Confirm the SD database loads.
6. Confirm CAT starts automatically or reports an offline state without blocking operation.
7. Open the displayed IP address or mDNS hostname in a browser.

## Before upgrading an existing unit

- Export or copy `/nbd106/memories.json`.
- Record the configured hostname and radio profile.
- Keep the previous known-good firmware build for rollback.
- Do not reformat the SD card as part of the branding upgrade.
