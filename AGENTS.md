# Working on Sheets47

## Scope and branches

- The current target is a standalone DMCP5 `.pg5` program for DM32. The "47"
  name refers only to layout resemblance to C47/R47; there is no dependency or
  integration. DM42n support is not assumed and would need separate work.
- The product must have a familiar graphical spreadsheet UI: a visible cell
  grid, row/column headings, selection, formula editing, ranges, and scrolling.
  Use the DM32 display as the main workspace. A headless engine is an
  internal calculation component; engine selection must serve the graphical UI.
- "Onsheets" and "offsheets" are internal engineering/design terms only. Do not
  use them in application labels, menus, help, or user-facing documentation.
  Present features by their normal names, including future advanced tools.
- The foundation is on `main`; the user created `dev`. Development of `sheets47`
  version `0.1.0` is now authorized on `dev`, using Spreader and the agreed grid
  design. Own saved data/configuration belongs under `/SHEETS47` on the device.
- Preserve battery life: no busy polling, periodic UI redraw, or blinking cursor.
  Sleep while idle, refresh changed LCD rows, and avoid cursor-driven disk writes.
- Keep tools, downloads, tests, logs, and build output in this repository where
  practical. Share reproducible setup and evidence; keep large local toolchains
  and scratch output ignored. Explain local patches and qualification limits.
- Reuse Spreader's existing functions and spreadsheet semantics as the seed.
  Register functions once for validation, categorized menus and help; add missing
  scientific basics through its evaluator, not a parallel parser. Physical keys
  provide navigation, menus and numeric/arithmetic entry, not printed scientific
  shortcuts. Trigonometric formulas use radians and explicit conversions.
- Keep the portable spreadsheet backend behind an adapter. Keep DMCP headers,
  keypad codes, LCD access, and filesystem calls in the platform layer.
- Read `docs/research/engines.md` before selecting or importing an engine.
  Recommendations are provisional until cross-linking and memory measurements.

## Resources and dependencies

- The user explicitly authorizes running, testing, reading, creating and editing
  PG5Dock as required for development, including its GUI, headless runner,
  compatibility services and local test data, without a separate permission
  question for ordinary task-related use. Its canonical project directory is
  `/home/jacober/Projects/PG5Dock`; retained staging work is in
  `/home/jacober/Projects/github/pg5dock`. Follow managed sandbox permissions.
  This authorization does not replace the explicit deletion-approval rule.
- Use PG5Dock to exercise the built ARM `.pg5` and device adapter, alongside
  portable host tests. Its verified local profile executes selected original
  DMCP5 ROM drawing/menu routines and maps matching QSPI resources; hardware I/O
  remains bridged. It is not a full firmware cold boot or peripheral emulator.
  Its success and heap figures do not establish device timing, power, physical
  USB/QSPI behavior or hardware memory measurements. See
  `docs/changes/2026-11-25-pg5dock-services.md` for tested scope.
- Use `/home/jacober/Projects/Brainbox` as an authorized, read-only reference
  collection. Its inventory and findings are in `docs/research/brainbox.md`.
- Do not make builds depend on Brainbox or copy entire resource trees into Git.
  Import only selected dependency files, with exact upstream identity, licenses,
  notices, checksums, and any local changes recorded in `third_party/`.
- Use the official DMCP5 SDK as the future baseline. Brainbox's standalone
  `DMCP_SDK-master` is for the older platform.
- Do not blindly run reference Makefiles: build and failure paths can delete
  files, and some USB interfaces are preliminary or newer than local firmware.

## Filesystem and deletion

- Ordinary task-related reading, creation, edits, and command execution are
  authorized within `/home/jacober/Projects/github` and its repositories.
  Existing workspace authorizations also apply.
- Ask before accessing or modifying other locations unless already authorized
  by the user or required by applicable task instructions. Sandbox rules still
  apply. Brainbox reference access is explicitly authorized.
- **Always obtain explicit user approval before deleting any file or directory,
  anywhere.** This includes temporary files, generated output, diagnostics,
  caches, setup scripts, backups, and empty directories.
- Before deletion, identify the exact paths and reason and wait for the user's
  explicit response. General task authorization or automatic approval does not
  authorize deletion. Do not bundle deletion into another action.
- Inspect build scripts for cleanup side effects, including `make clean`, error
  recovery, installers, `git clean`, and recursive removal. Prefer a fresh output
  directory when possible. Never implement automatic cleanup without approval.

## Development

- This is an ARM/DMCP5 project. Do not use TI CEdev tools for DMCP5 builds.
- For any actual TI-84 Plus CE C/C++ work, the sole tool installation is
  `/home/jacober/Projects/CEdev`; source its `env.sh` in the command shell before
  building, generating resources, or testing. Reuse its configured ROM, library,
  and launcher paths. Keep CE tool updates inside that kit, use real tool
  directories, and do not create parallel installs or compatibility symlinks.
- Keep project sources and build output in this repository. Do not install
  toolchains or modify hardware firmware as an incidental setup step.
- Record the ARM compiler, SDK revision, interface requirement, target flags,
  program/section sizes, and measured heap use when builds become available.
- Test meaningful formula behavior, structural edits, allocation failure,
  persistence failure, and power/resume behavior. Do not claim hardware support
  from a host test or a successful compile alone.

## Required regression gate

- For any significant change to the engine, formula handling, UI/input, storage,
  platform adapter, dependencies or build, run `python3 -B tools/check.py` before
  treating the change as complete or copying a build into the DM32 directory.
  It runs host integration/allocation tests, retained independent math/function
  references, sanitizers, the ARM build, persistence and actual-binary PG5Dock
  function/menu/power checks, then refreshes the local review package.
- Keep every exposed function covered, including scientific domains, tiny
  nonzero values, rounding, statistics, errors, dependencies and result ranges.
  Golden references come from the independent high-precision generator; ordinary
  tests must not derive expected values from Spreader or silently skip failures.
- Record the tested artifact hash. PG5Dock evidence is not physical DM32 timing,
  memory, power or USB qualification. Retain failed diagnostics; do not add cleanup.
