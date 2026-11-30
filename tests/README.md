# Verification

For every significant change, run `python3 -B tools/check.py` from the repository
root. This is also `make check`. It requires the installed ARM compiler and
PG5Dock with its existing verified DMCP5 3.58 inputs. No TI tools are needed.

The gate includes normal/sanitized host integration and allocation tests,
**1,051 independent math/function reference cases**, ARM cross-linking,
three-process host persistence, actual-release ARM execution under PG5Dock,
screenshots and release/provenance verification. A failure stops the gate.
Release preparation also verifies the consumer `pkg/` and its versioned ZIP:
qualified PG5 identity, all 107 catalog entries, required notices, local README
links, file checksums, ZIP integrity, and an exact archive/directory comparison.
All diagnostics, virtual disks and screenshots are retained without cleanup.
Failed build/test commands also get a uniquely named diagnostic copy, so a
later retry does not overwrite the only failure record.

## Independent function references

`function_examples.json` covers all 107 catalog names. `function_cases.json`
adds signs, all ATAN2 quadrants, tiny and large values, logarithms, powers,
factorials, optional arguments, a rounding/precision matrix, sample/population
statistics, domain/overflow errors, precedence, leap dates, text regressions and
literals longer than 17 significant digits.
`generate_function_cases.py` produces references independently of Spreader using
mpmath at 80 decimal digits, accounting for binary64 input values. Rounding cases
quantize scaled values to binary64 before independent integer rounding. The
retained references identify the oracle version and tolerances. Routine tests
use Decimal comparisons and require no third-party Python package. A relative
tolerance without a unit-sized absolute floor prevents zero from passing for a
tiny nonzero expected result. Domain errors are checked by their exact labels.

`function_regression.py` drives the real host adapter through its test-only REPL.
Both `tools/build.py host` and `host-sanitize` run it automatically and retain
`function-regression.json`, the input fingerprint and tested binary hash.
The test approach follows the range/domain/native separation of the user's
rpnCE TI-84 project; no TI application code or arithmetic policy is imported.

`pg5dock_checks.py` uses the same cases in the actual release `.pg5`, without a
test-only firmware or alternate guest engine. It supplies normal versioned test
workbooks on isolated virtual disks. Each formula checks its result against a
retained reference, including relative error for tiny values and ERROR.TYPE for
errors. Separate constant-result workbooks supply expected summary frames. AND,
SUM(IF()) and COUNTA cover every predicate and verify the exact passed/present
counts; positive and negative controls exercise both logical outcomes.
Host formula results are not used as the expected ARM calculation results.

PG5Dock also checks the actual device key adapter and scientific menu insertion,
public demo pixels, edit/recalculate/save/reopen, simulated off/on, native multi-cell insertion/undo/save, original
Setup/USB/Settings/System menus, console toggle, modeled transfer/eject and return
to the original DMCP launcher. Reports and screenshots identify the ARM binary.
Selected original ROM routines and bridged I/O do not establish real hardware
memory, response time, power, storage or USB behavior.

## Integration and failure checks

`host_tests.cpp` exercises dependencies, cycles, errors, copy/fill/row edits,
bounds, revision-aware undo/redo, menu navigation and insertion for all catalog
entries, argument shortcuts, unchanged-frame suppression, bounded result ranges,
spill ownership, rejected partial-result copy/paste with clipboard preservation,
malformed range bounds, source-only persistence, partial writes and corrupt-save fallback.
`review_regressions()` covers the 29 November refactor findings: confirmation
questions that other keys cannot replace or bypass, SHIFT redraw, GO TO keys,
the REF input limit, the formula bar in sub-modes, selection reset, typed number
rules and long literals, load/save agreement on record validity, oversized head
files, generation probing without content reads, and Open without write access.
The 30 November additions check RANGE → FORMAT on a whole selection, hand-written
Fixed2/Scientific text including halfway rounding, and ASCII-only case mapping.
`review_fix_regressions()` checks atomic function insertion under allocation
failure, recovery from generations with invalid calculated ranges, protection of
the last loadable head during partial writes, allocation failures throughout
Load/Save, and retention of adapter error codes across subsequent reads. Prior
generations are rebuilt during Save; memory exhaustion aborts without writing
and never triggers fallback to an older generation during Open.
C++ and project C allocation sweeps exercise edit/undo/redo and extended text,
lookup, conditional, scientific, date and multi-cell formula paths. Failed
operations must leave the committed worksheet usable and unchanged.
`dmcp5_tests.cpp` checks the actual file/input/menu adapters against SDK stubs.

The same suite runs under address, undefined-behavior and leak sanitizers.
`host_roundtrip.py` verifies Save/Open across three real host processes. The
REPL and screenshots use the real application/renderer. Compiled allocation
peaks remain partial host measurements, not target heap figures.

See [building](../docs/building.md), [function reference](../docs/functions.md)
and [the versioned validation record](../docs/validation-0.1.0.md). Actual DM32
key scanning, memory/stack, timing, power/resume, USB handoff and interrupted
writes still need physical device qualification.
