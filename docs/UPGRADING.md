# Upgrade and Compatibility Notes

## Upgrade from v114 / firmware 0.1.32

No memory schema conversion is required. Version 1.0.0 promotes the validated v114 runtime with public branding and documentation changes.

The installer guards the core runtime files against the expected v114 hashes. It refuses an unexpected local version instead of overwriting it.

## Preserved internals

The following legacy internals intentionally remain in 1.0:

- Repository working path: `/shared/repos/nbd106`
- SD directory and database: `/nbd106/memories.json`
- Internal C++ `nbd` namespace and class names
- NVS preference namespaces beginning with `nbd-`
- Existing command prefix `g106` for CAT diagnostics

Renaming those internals offers no user benefit for 1.0 and would create migration and regression risk.

## Changed public identity

- Product: **MemPuck**
- Edition: **G-Series**
- Release: **1.0.0 “Turken”**
- New-device hostname/AP prefix: `mempuck-`
- Amber theme label: **MemPuck Amber**

Existing saved custom hostnames are not overwritten.

## Rollback

The installer creates timestamped copies of replaced files under `.install-backups`. Reinstall the previous firmware build or restore those files if a build or field test exposes a regression. The SD database is not modified by this package.
