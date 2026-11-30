# Building sheets47 0.1.0

All application source, selected dependencies, tools, tests, logs, and output
live in this repository. Brainbox is a read-only structural reference, never a
build input. No build command downloads dependencies, installs system software,
changes firmware, or runs cleanup. Host work uses the normal C++ compiler;
DMCP5 work uses the ARM compiler below. TI CEdev tools are unrelated.

## Required checks for significant changes

Run `python3 -B tools/check.py` (or `make check`) after significant changes and
before copying a new build into the DM32 directory. It runs the normal and
sanitized integration suites, 1,051 independent math/function cases in each,
the ARM build, host persistence and actual-application PG5Dock checks. It then
refreshes screenshots, provenance checks and the matching local review package.
No step deletes files or installs the result on a calculator.

The retained references in `tests/function_cases.json` were generated with
80-digit mpmath arithmetic. Routine checks use only Python's standard library;
mpmath is needed only for deliberate regeneration with
`python3 -B tests/generate_function_cases.py`. Binary64 input and intermediate
rounding policy, relative tolerances and the generator's identity are retained.
Zero cannot pass for a tiny nonzero expected answer.

PG5Dock loads the actual release `.pg5` and evaluates the same references as
Boolean checks in bounded public test workbooks. Every result is compared
against separate constant TRUE/FALSE workbooks, using aggregate pass/presence counts and positive/negative controls.
The tests include negative controls, numeric errors, categorized menu insertion,
save/reopen, simulated off/on and original DMCP5 3.58 menus. Output stays under
`build/pg5dock-functions-*/`; `build/pg5dock-validation.json` identifies the tested
artifact. This is simulator evidence, not a physical DM32 measurement.

## Host checks and graphical view

Requirements: Python 3 and a host compiler with C++20 support (tested with GCC
15.2). The engine and helper source closure is already in `third_party/`.

```sh
python3 -B tools/build.py host --jobs 2
python3 -B tools/host_viewer.py
```

The first command builds and runs the checks, including all 107 registered
functions, scientific domains, categorized-menu insertion, bounded spills and
allocation failure in the expanded function families. The second opens an optional Tk
window showing the actual application's monochrome renderer and Spreader
backend. It needs Python's standard tkinter module and a graphical session.
It is a host interface, not a DMCP5 emulator. Its data is confined to
`build/host/SHEETS47/`; pixel output and test results are in `build/host/`.
Closing the viewer does not implicitly save a draft or delete files.

The host suite also compiles the real DMCP5 file/input/menu adapters against
the pinned SDK, redirecting firmware services to test stubs. These checks cover
protected writes and system-menu access after save failure; they do not emulate
the DM32 keyboard scanner or physical storage. See the
[0.1.0 repair notes](changes/0.1.0-storage-menu-fix.md).

An additional compiler instrumentation pass runs the same checks under
AddressSanitizer, UndefinedBehaviorSanitizer and LeakSanitizer:

```sh
python3 -B tools/build.py host-sanitize --jobs 2
```

Its outputs are separate in `build/host-sanitize/`. LeakSanitizer may need an
untraced execution environment; it cannot inspect threads under the managed
sandbox's tracing. Keep a failed diagnostic when investigating that distinction.
Compiler temporary directories are configured under each build directory.

`python3 -B tests/host_roundtrip.py` additionally checks Save/Open through the
actual host filesystem across three application processes. Its append-only
sample generations and logs stay under `build/host/`.

## PG5Dock: local ARM binary execution

The user authorizes ordinary use and modification of the separate
`/home/jacober/Projects/PG5Dock` project for development. Its `AGENTS.md` records
that authorization. Launch its GUI with `start.sh`, or test the actual built
Sheets47 ARM binary from this repository:

```sh
python3 -B /home/jacober/Projects/PG5Dock/run.py dist/sheets47-0.1.0/sheets47.pg5 --headless --disk build/pg5dock-disk --keys F5 F4 --snapshot build/pg5dock-demo.pbm
```

This uses a separate virtual disk and executes the real program's ARM code and
device adapter. It complements host tests. PG5Dock implements selected DMCP5
services; it does not boot the original firmware or reproduce the complete
hardware. Its guest heap, timing, sleep and menu results are simulator evidence,
not hardware measurements. Selected DM32/C47 packages reach startup with verified
QSPI resources; complete workflows remain unqualified. Keep the explicit
deletion-approval rule for tool/test output too.

PG5Dock now accepts interface 3.18 and has an exact-hash DMCP5 3.58 profile,
alongside 3.56. It starts at the original DMCP menu, ready to load a `.pg5`.
The current Sheets47 artifact passed native Setup/USB/System menu and return,
serial-console toggle, simulated USB ownership, save/reopen and off/on checks.
An earlier build also passed the installed GUI workflow DMCP → Sheets47 → USB
→ DMCP; the matching report states whether the GUI was retested for the current
artifact. This remains selected ROM execution with bridged I/O; physical DM32
trials are still required.

The local `build/pg5dock-validation.json` report identifies the tested binary.
Release preparation includes it only when it matches the current artifact;
it does not require PG5Dock or private firmware inputs to build Sheets47.

## Portable ARM compiler

SwissMicros' own DMCP5 SDK [README](https://github.com/swissmicros/DMCP5_SDK/blob/dcd708bc7299b60efecb224238973de1aa0085ec/README)
directs developers to obtain the compiler from Arm. The SDK does not bundle one.
Spreader requires a newer C++ implementation than its GCC 10.3 example.
The approved local installation is Arm GNU Toolchain 14.3.rel1 for Linux x86_64,
target arm-none-eabi. Its directory is real, local, and ignored by Git.

```sh
mkdir -p .local/downloads .local/tools
curl -fL --max-time 1800 -C - https://developer.arm.com/-/media/Files/downloads/gnu/14.3.rel1/binrel/arm-gnu-toolchain-14.3.rel1-x86_64-arm-none-eabi.tar.xz -o .local/downloads/arm-gnu-toolchain-14.3.rel1-x86_64-arm-none-eabi.tar.xz
python3 -B tools/setup_arm.py
```

The setup tool verifies Arm's published SHA-256 before unpacking. It refuses
an existing installation directory rather than overwriting or removing it.
The archive remains cached. No shell profile or global PATH changes are needed.
Other hosts can provide `ARM_CXX` and `ARM_CC` paths to suitable installed tools;
the tested packaging tools currently default to the pinned local toolchain.
Using another compiler requires a new validation record.

## Device build and artifacts

```sh
python3 -B tools/build.py device --jobs 2
```

Output: `build/device/sheets47.elf`, raw image, link map, compiler stack-use
reports, per-source logs, `compile_commands.json`, `build.json`, and the packaged
`dist/sheets47-0.1.0/sheets47.pg5`. Program identity is lowercase `sheets47`.
The pinned SDK is DMCP5 3.58, revision
`dcd708bc7299b60efecb224238973de1aa0085ec`; this build requires interface 3.18.
Older firmware must be updated before loading this build. Setup opens the
firmware-owned USB menu for disk access and serial-console controls.
This build explicitly requires the **DM32** system keymap (`0x32334d44`, ASCII
`DM32`) in its program header, matching the native DM32 application. Packaging
rejects a wildcard or another keymap. A DM42n build would need its own appropriate
keymap requirement and validation; this artifact is prepared for the user's DM32.
The historical [16 November header verification](validation/2026-11-16-dm32-header.json)
identifies that earlier metadata-only build. Later onsheets increments have
their own binary hash in the current validation record.
The ARM flags follow the SDK's Thumb/ARMv7E-M, hard-float, FPv4-SP-D16 ABI.
The project uses size optimization (`-Os`), section garbage collection, C++20,
single-threaded Spreader, exceptions, and release assertions. Since the
29 November refactor the C++ sources are also compiled for link-time
optimization (`-flto`, one partition). The SDK startup assembly and
`pgm_syscalls.c` stay ordinary objects so the program header and firmware
hooks are kept; platform hooks that only library code references are marked
`[[gnu::used]]` for the same reason. With LTO, per-function stack sizes come
from the link step and are written to `build/device/stack/ltrans0.ltrans.su`;
older per-object `.su` files left in `build/device/` from earlier builds are no
longer read. The derived linker script retains the SDK's 8 KiB static RAM and
1 MiB flash declarations. The build records actual requirements and must fit
those regions.

The device image avoids library code that only serves a console the
calculator does not have: the platform supplies the C++ terminate handler and
newlib's assertion hook (both show a stop message on the LCD), Spreader's fatal
path calls `abort()` without `fprintf`, NOW/TODAY use `gmtime_r` on the
zone-less RTC clock, and the formula scanner has no stdio input path. Since
30 November no printf-family call remains: status text is assembled by
`src/util/text.hpp`, and Fixed2/Scientific cell text by
`src/engine/number_format.cpp` from Spreader's shortest decimal. Host and device
builds both define `SYS_STRING_ASCII_ONLY=1`, which keeps only the ASCII subset
of sys_string's case and property tables; remove it before accepting
non-ASCII text. See
[the 29 November refactor review](reviews/2026-11-29-refactor.md) for the
measured effect of each change.

An engine exception does not imply a transaction succeeded; see the adapter
and failure tests. A linked `.pg5` is not proof of device compatibility. Real
DM32 keymap, memory, filesystem, and power trials are still required. DM42n
support would need separate implementation and validation.
See [the user guide](user-guide.md) and [validation record](validation-0.1.0.md).

## Dependencies and transparency

`third_party/sources.lock.json` pins source revisions. Every imported snapshot
has checksums, upstream identity, original licenses, and integration/patch notes.
`tools/vendor_sources.py` can establish selected snapshots from cached archives;
it refuses to overwrite modified files. Re-importing a patched snapshot therefore
needs deliberate handling, not an automatic reset. The compiler's original
license bundle is in `third_party/arm-runtime/`.

Build output and toolchains are ignored, while scripts, patches, source, tests,
and human-readable evidence are shared. There is no `clean` target. Before
deleting any archive, intermediate, generated output, or other path, identify
the exact paths and obtain explicit approval under AGENTS.md.

After the three build/check modes and the roundtrip test pass, run
`python3 -B tools/export_screenshots.py` and `python3 -B tools/prepare_release.py`
to prepare the local review package, matching source archive, licenses, hashes,
and tracked validation record. This performs no commit, remote publication, or
hardware upload. `python3 -B tools/vendor_audit.py` verifies imported sources
without requiring the archive cache; `--record-patches` deliberately records
new local source changes against the original cached archives.

## User release package

The regression gate finishes by preparing `pkg/` and
`dist/Sheets47-0.1.0.zip`. The ZIP contains one `Sheets47-0.1.0/` directory
whose complete file contents match `pkg/`; the archive is kept outside that
directory. `tools/package_release.py` refuses stale build fingerprints or a
program without matching qualification, verifies the PG5 target/version and
checksum, and checks every archive entry against the directory. File hashes
are listed in `pkg/SHA256SUMS.txt`; an archive hash is written beside the ZIP.

The packaged `SHEETS47.pg5` is a byte-for-byte copy of the qualified
`dist/sheets47-0.1.0/sheets47.pg5`, retaining its DM32 target header. Program
filename case changes; program bytes do not. The consumer ZIP contains the
application, quick start, four-page PDF guide, function reference, six display
captures, two overview images, and complete license texts. No firmware or
compiler is included. The separate review/source package remains available
under `dist/sheets47-0.1.0/`.

`tools/release_media.py` captures new frames through the actual host application
and renders the cover, workflow plate, and PDF. It uses the installed Cairo,
Pillow, and document fonts; there are no downloads. The printed guide uses
A4 pages and embedded document font subsets. Captures and logs are retained in
unique `build/release-media-*` directories. Edit the quick start in
`docs/release/README.txt`. Product copy remains separate from technical evidence.

To refresh only the release materials after documentation changes, run
`python3 -B tools/prepare_release.py`; this still verifies matching current
host/sanitizer/device builds and qualification. Significant program or packaging
changes require the full `python3 -B tools/check.py` gate. Preparing these files
does not commit, merge, tag, publish, or install anything.
