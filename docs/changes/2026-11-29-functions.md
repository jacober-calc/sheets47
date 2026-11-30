# Function catalog and scientific basics — 29 November 2026

The current target is DM32. The name refers only to layout resemblance to
C47/R47. Spreader is the seed for the calculation and spreadsheet behavior.

## Changes

- One catalog exposes 82 pinned upstream function names and 25 math/scientific
  additions, with eight submenus, argument signatures and insertion hints.
- New scalar functions use Spreader's existing parser, coercion, errors and
  dependency tracking. Trigonometry uses radians and explicit conversions.
- SHIFT + F4 inserts an argument comma; SHIFT + F5 inserts a text quote.
- Bounded multi-cell results, including TRANSPOSE, preserve their owning formula
  through row edits, undo/redo and persistence. Calculated children are not saved
  as constants. Existing grid, source, input and history bounds are retained.
- NOW/TODAY use the clock during calculation without idle polling. INDIRECT
  cannot generate references outside the worksheet bounds.

## Regressions found during this work

The expanded independent tests observed and now cover these failures:

| Trigger | Observed before correction | Required behavior |
| --- | --- | --- |
| Insert a row above a TRANSPOSE result | Null extension-cell access during recalculation | Regenerate children at the owner's new position |
| `MAX(0,0,0)` | Smallest positive normal double | Zero |
| `MAX(-3,-2,-1)` | Positive initializer could dominate negative data | -1 |
| `2+3*4` | 20 | 14 |
| `ROUNDUP(-1.21,1)` | -1.2 | -1.3 |
| `ROUNDDOWN(-1.29,1)` | -1.3 | -1.2 |
| `TRIM(" a   b ")` | Internal repeated spaces remained | `a b` |
| HOUR/MINUTE of TIME(12,34,56) | 13 / 35 | 12 / 34 |
| LOG10 / ATAN2 | Function names containing digits were not recognized | Use registered functions |
| `0.36787944117144233` | A finite 17-digit literal was rejected | Accept the literal and engine output of that value |

Rounding precision no longer clamps at +/-17 decimal places. Numeric overflow
uses the normal error conversion. Allocating scalar-function paths allow
allocation failure to reach candidate rollback. Imported source identity,
licenses, checksums and exact patches remain in `third_party/spreader/`.

## Required checks

`python3 -B tools/check.py` is the required gate for significant changes. It runs
the current integration/allocation checks and independent math/function cases in
normal and sanitized host builds, the ARM build, host filesystem roundtrip,
and actual-release PG5Dock checks before preparing the review package.
The [current validation record](../validation-0.1.0.md) identifies the resulting
binary and exact outcomes. The [test guide](../building.md#required-checks-for-significant-changes)
explains the retained 80-digit references and native execution approach.

PG5Dock evaluates all reference predicates in the actual application, verifies
pass/presence counts against constant-result workbooks with positive/negative
controls, and checks multi-cell row insertion/undo/save and menu/power workflows.
Its selected original ROM routines and bridged I/O do not establish physical
DM32 timing, total memory, power, storage or USB qualification.
