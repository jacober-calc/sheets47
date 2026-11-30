# Pre-commit review — 29 November 2026

Version remains 0.1.0. This review precedes the user's independent second and
third-party checks and does not commit or merge any branch.

## Findings addressed

- Copying a calculated result child without its owner could capture an empty
  clipboard and erase a destination. Clipboard capture now lives in the
  workbook adapter, stages its result before publication, and refuses unsupported
  partial-result copies/pastes. Failure preserves the prior clipboard and sheet.
- Public range operations now reject reversed and out-of-grid ranges before
  unsigned sizes or upstream grid access are used. Out-of-grid value reads are
  bounded too. Invalid format values cannot silently succeed on an empty range.
- Overlapping vertical-result fills could overwrite another formula owner and
  leave invalid linked references, crashing during destruction. Spill collision
  checks now protect other owners; calculated extension cells are detached before
  copy/fill transforms and regenerated through Spreader's normal recalculation.
- Reference-free formulas have no reference table. Copy/move now handle that
  case, including ordinary expressions such as SUM(1,2).
- A fixed time-component tolerance could turn a valid fraction just before
  midnight into 00:00. Compensation is now bounded by one representable input
  step and constrained to the current day.
- Removed an unused renderer variable. Failed build/test commands retain a
  uniquely named diagnostic before a retry can replace their normal log.

The review reproductions are retained locally under `build/review/`. Regression
checks cover clipboard preservation, malformed ranges, overlapping and cross-tile
result transforms, constant-formula copying, source-only undo/redo and allocation
failure. PG5Dock also exercises partial copy/paste protection and overlapping
fill through the actual device key adapter, then saves and reopens the results.
The independent numeric matrix includes the end-of-day component regressions.

## Evidence and confidence

The [versioned validation record](../validation-0.1.0.md) is refreshed only after
the full regression gate succeeds and identifies the exact artifact and counts.
The [test guide](../building.md#required-checks-for-significant-changes) distinguishes integration checks,
independent numeric references and actual ARM execution under PG5Dock.

Confidence is strongest in the exercised numerical, transactional and UI paths.
This is a useful baseline for independent review, not proof that every upstream
or application path is correct. Physical DM32 memory, latency, power, keypad and
storage/USB qualification remain outstanding for this exact binary.

## Useful targets for the independent reviews

- Spreader's local patches, formula/extension ownership and allocation failure
  during structural edits; preserve generated lexer/parser exception fixes.
- The large application event dispatcher, duplicated alphabet-bank definitions,
  and compact formatting that make future changes harder to review.
- Full-engine reconstruction per edit and source-only history: measure target
  peak memory and latency before replacing this conservative rollback model.
- Broader date/numeric boundaries, formula-token grammar, and clipboard/result
  semantics beyond the retained cases. Static copies of result children and
  independent formatting of calculated children remain limited.
- Build/release reproducibility and exact validation/artifact provenance.
  For vendored files, establish build reachability and upstream provenance before
  proposing removal. File deletion still requires explicit user approval.
