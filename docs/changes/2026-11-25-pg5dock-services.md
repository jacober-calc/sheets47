# PG5Dock firmware and service coverage — 25 November 2026

The user clarified that the astronomy reference is **NAV47**, rather than a
separate ASTRO application. PG5Dock has been extended using the selected local
NAV47, CHESS47, DM32, C47 and Sheets47 binaries, the official pinned SDK, and
verified local DMCP5/QSPI inputs. No Sheets47 executable or physical calculator
firmware was changed for this work.

The canonical tool remains `/home/jacober/Projects/PG5Dock`; retained staging is
`/home/jacober/Projects/github/pg5dock`. Source, pinned runtime, private binary
inputs, virtual disk, test evidence and update backups remain in those projects.
Firmware/resources remain ignored local inputs, not published application code.

## What changed

- The exact DMCP5 3.56/DM32 2.11 ROM profile now executes original drawing,
  fonts, formatting and selected menu routines. Application ARM code continues
  to execute unchanged. The profile initializes the verified OS RAM data, rather
  than executing the hardware reset/startup sequence.
- Matching QSPI data is validated and mapped. Stock DM32 and the supplied C47
  now reach idle screens, alongside Sheets47, NAV47 and CHESS47. Full workflows
  in all five apps have not been qualified.
- Actual setup menus open and return in Sheets47, NAV47, CHESS47 and DM32.
  DM32 uses orange shift then C; the three standalone apps use their own blue
  Shift+0 shortcut. The desktop System escape remains available independently.
- Host-backed files support scoped write permission, FatFS-style errors,
  read/write/seek/close, flush, and confined file-selection callbacks. This is
  not a raw FAT volume or the firmware's sector-level filesystem stack.
- USB disk transfer models exclusive ownership: close app files, pause, copy
  through the shown desktop folder, eject, then resume. NAV47's original USB
  menu item exercises that handoff. There is no electrical USB device or
  mass-storage/serial endpoint.
- Keyboard controls now distinguish presses, releases and held keys, including
  simultaneous holds, arrow repeat and delayed-read timeout. They model logical
  scanning results, without electrical row/column scanning or contact bounce.
- Idle/clock/auto-off scheduling and in-session off/on are modeled. Supported
  400×240 BMP off-images are read when an application requests them; screenshots
  can be saved. Sheets47 currently retains its worksheet on power-off.

## Evidence and remaining boundary

Eight existing bridge regression cases and thirteen new ROM/service cases
passed, with no skips. These include all five startups, native setup/return,
NAV47 USB handoff, file errors/protection, keyboard repeat/timeout, BMP handling,
a real ARM file callback, auto-off/clock-wake flags, and Sheets47 save/reopen/off-on.
The Sheets47 demo matches the same application's host renderer byte for byte
with the original ROM profile too. Details and binary identities are in
PG5Dock's `docs/validation.md` and `docs/validation.json`.

The statement in the earlier [storage-menu repair notes](0.1.0-storage-menu-fix.md)
remains accurate for that repair's C++ tests with stub firmware services. The
new ARM workbench adds a separate layer of testing. It still does not qualify
physical keyboard scanning, hardware USB, flash/QSPI contention, wake latency,
battery draw, full peripheral cold boot, loaders or production diagnostics.
Unknown services/actions stop explicitly; deletion/format operations are denied
or unsupported. Hardware trials remain necessary.

The shared OS implementations are in the separate firmware image. `.pg5`
applications call those services; their menu/USB support does not mean each app
contains the complete firmware or peripheral implementation. See the official
[DMCP5 SDK](https://github.com/swissmicros/DMCP5_SDK) and
[development manual](https://technical.swissmicros.com/dmcp/devel/dmcp_devel_manual/).
