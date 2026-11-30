# Local integration

The project build compiles the core and shipped parser/lexer sources directly, avoiding upstream
CMake's dependency downloads, Catch2, wrappers, and parser regeneration.
`SPR_SINGLE_THREADED=1` selects single-threaded reference counting. Release
assertions are disabled with `NDEBUG`; application validation remains explicit.
Exceptions stay enabled because Spreader uses allocation exceptions. The target
disables RTTI; Spreader's checked dynamic casts are assertions, absent in this
release configuration. Tests use the same engine configuration.

Version 0.1.0 now exposes all 82 upstream function names and 25 original
Sheets47 math/scientific additions through a shared categorized catalog in
`src/engine/functions.hpp`. Scientific operations are registered as ordinary
Spreader scalar functions, using `src/engine/spreader_scientific.hpp` (MIT),
its argument coercion, errors, dependency tracking and parser. No alternate
evaluator is substituted. Original imported hashes remain in SNAPSHOT.json.

Local source changes (original hashes are retained in SNAPSHOT.json):

- `generated/formula-parser.h`: remove `YY_NOEXCEPT` from the parser stack
  constructor. Its vector allocation was observed to terminate the process
  at the seventh injected C++ allocation, preventing candidate rollback.
- `inc/spreader/cell.h`: remove `noexcept` from the three allocating cell factory
  methods. Their pool allocation can throw independently of value construction.
  Cell constructors/destructors that do not allocate retain their declarations.
- `src/scalar-date-functions.h`: permit the DMCP5/newlib port to compile the
  existing `time`/`localtime_r` branch. No Unix platform macro is spoofed.
  NOW/TODAY now use the existing device RTC-backed time service at calculation
  time only. Failed time/localtime reads return a numeric error; no polling is
  introduced. Date serials use upstream semantics.

Do not regenerate the parser without carrying its allocation patch forward.

- `src/formula.cpp`: RAII-owned scanner input, scanner cleanup if construction
  throws, and no redundant buffer switch. `generated/formula-lexer.cpp`: throw
  `bad_alloc` instead of exiting on scanner fatal allocation failures, and free
  the not-yet-owned buffer state if its stack setup throws. The adapter catches
  the exception and retains the committed workbook. Parser regeneration must
  preserve these generated-file changes too.
- `inc/spreader/cell-grid.h`: under `SHEETS47_SMALL_GRID`, use three levels of
  4-by-8 pointers instead of the desktop 16-by-1024/256-by-2048 tiles. The native
  maximum remains above the application's A1:Z256 limit. This changes storage
  granularity, not cell/reference/recalculation algorithms. An initial host
  fault-sweep run showed a 22.5 MB C++ allocation peak with desktop tiles,
  making that configuration inappropriate for this target.
- `src/cell.cpp`: under the same option, allocate cell pools in pages of 32
  units instead of 1,024. Both host tests and device builds select the small
  configuration. Host memory observations are not target heap measurements.
- `inc/spreader/cell-grid.h`: the tile destructor now releases owned child
  pointers even when the populated count is zero. A failed child allocation can
  leave a partially built branch before its count propagates upward. The first
  Address/LeakSanitizer run detected two leaked 280-byte host tiles during the
  fault sweeps; its diagnostic is retained locally under `build/qualification/`.

- `src/functions/true-function.h` and `finite-scalar-function.cpp`: append IDs
  and registrations for the 25 scientific additions, preserving upstream IDs.
- `src/scalar-function.h`: remove unconditional `noexcept` from allocating
  multi-argument scalar evaluation/invocation. Text operations and ADDRESS can
  allocate; exceptions must reach the adapter's candidate rollback handler.
- `src/functions/func-indirect.cpp`: bound text-generated references to the
  same 26-column/256-row worksheet under `SHEETS47_SMALL_GRID`.
- `src/sheet.cpp`: bound each formula's spill extent before reserving extension
  cells under the same flag. The adapter still checks total populated cells.
  `inc/spreader/sheet.h`: expose read-only spill-cell identification so source
  reconstruction does not turn calculated children into persisted constants.

- `src/formula.l` and `generated/formula-lexer.cpp`: in the existing column
  action, recognize registered digit-bearing function names (LOG10, ATAN2)
  from the bounded in-memory Flex buffer. Unknown names remain syntax errors;
  cell references and quoted text retain their original tokenization. Keep the
  mirrored source action and shipped scanner together during regeneration.
- `src/scalar-numeric-functions.h`: ROUNDUP/ROUNDDOWN operate away from/toward
  zero for negative values too; truncate fractional precision arguments.
- `src/scalar-string-functions.h`: TRIM collapses repeated internal ASCII
  spaces in addition to removing leading/trailing spaces.
- `src/scalar-date-functions.h`: HOUR/MINUTE/SECOND extract components from
  truncated seconds (with a small floating-point tolerance) rather than rounding
  hours/minutes upward from the next smaller component.

- `src/sheet.cpp`: discard calculated extension cells before row/column
  insertion, then recalculate them at their new positions. The expanded spill
  regression and sanitizer exposed a null extension-cell access when a moved
  formula retained an unchanged extent.
- `inc/spreader/numeric.h`: initialize MAX with `lowest()` rather than the
  smallest positive normal float. Zero-only and all-negative data now work.
- `src/formula.l` and the mirrored generated lexer: return separate addition/
  subtraction tokens from signed-number matches. This preserves multiplication
  and power precedence in expressions such as `2+3*4` and `10-2*3`.
- `src/scalar-numeric-functions.h`: retain binary64's usable decimal exponent
  range when rounding instead of clamping precision to +/-17; nonfinite final
  values pass through the engine's normal #NUM! conversion.

- `inc/spreader/floating-decimal.h`: accept all 17-digit decimal mantissas,
  rather than rejecting those numerically larger than the leading digits of
  DBL_MAX. This restores parsing of finite literals such as
  `0.36787944117144233`, including values printed by the engine itself.

- `src/sheet.cpp` / `inc/spreader/sheet.h`: share extension-cell detachment
  between insert and copy/fill transforms. Calculated children are removed
  before grid transforms retain tile references, then regenerated by normal
  recalculation. Overlapping vertical-result fill previously left invalid
  extension references and crashed during destruction. Cross-tile copy/fill,
  undo/redo and C++/C allocation rollback now have explicit regression coverage.

- `src/formula.cpp`: another formula owner blocks spill output. Previously any
  formula cell was treated as available output, which could overwrite an owner
  and leave dangling links during overlapping result fills.
- `inc/spreader/cell.h`: copy/move tolerate a null reference table, as produced
  by constant formulas such as SUM(1,2). These formulas need no reference rewrite.
- `src/scalar-date-functions.h`: extract whole seconds with compensation limited
  to one representable input step, capped within the current day. A fixed
  tolerance incorrectly changed valid fractions just before midnight into 00:00.

29 November 2026 refactor (footprint and long literals; see
`docs/reviews/2026-11-29-refactor.md`):

- `inc/spreader/error-handling.h`: under `SHEETS47_DMCP5`, `fatalError()` calls
  `abort()` without `fprintf(stderr, ...)`. The calculator has no console stream,
  and the inline call linked newlib's `vfprintf` and FILE machinery into nearly
  every engine object (about 9 KiB). `abort()` reaches the platform `_exit`
  handler, which shows the stop on the display. Host builds still print.
- `src/scalar-date-functions.h`: under `SHEETS47_DMCP5`, NOW/TODAY convert with
  `gmtime_r` instead of `localtime_r`. The DMCP5 RTC keeps local wall time and
  the platform `_gettimeofday` encodes it without a zone, and newlib has no TZ
  set, so both functions return the same fields. `localtime_r` linked newlib's
  TZ parser, `sscanf` and two wide-character tables (about 37 KiB). Host builds
  keep `localtime_r`.
- `inc/spreader/floating-decimal.h`: `FloatingDecimal::Builder` keeps the leading
  17 significant digits of a longer literal, rounding half up on the first
  dropped digit, instead of rejecting it. Formula literals such as
  `=0.12345678901234567891` previously produced a syntax error, and typed
  constants, criteria text and the lexer share this builder. A result may differ
  from correct rounding of the full literal by one unit in the last place.
  Literals of up to 17 digits convert exactly as before.
- `src/formula.l` and the mirrored `generated/formula-lexer.cpp`: define
  `YY_INPUT` as end of input. Formulas are scanned only from in-memory buffers
  that never refill, so the default stdio input (`fread`/`getc`) was unreachable
  but linked about 3 KiB of stdio. Keep both copies together on regeneration.

30 November 2026 (user-approved footprint follow-up):

- `src/functions/finite-scalar-function.cpp`: the twenty single-argument
  Sheets47 scientific additions (ABS through FACT) share one node,
  `Sheets47UnaryNode`, instead of one `FiniteScalarFunction` instantiation each
  (about 13 KiB). Argument handling is the single
  `FiniteScalarFunction<ScalarNumberArgument>` instantiation, so coercion,
  errors and array handling are Spreader's; `execute()` applies the selected
  operation (`apply_unary` in `src/engine/spreader_scientific.hpp`) to the
  coerced number and converts the result through `Scalar(double)` as before.
  4,011 formulas, including ranges, text, logical and error arguments to every
  one of these functions, gave identical results before and after.
