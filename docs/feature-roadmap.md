# Feature dependency roadmap (engineering)

Updated 29 November 2026. The user confirmed **core spreadsheet functions first**,
calling these **onsheets** internally. Future advanced features are **offsheets**
internally. These are backend engineering and design terms only: they must not
appear in the application experience, menus, labels, help, or user-facing guides.
Features use ordinary names such as Edit, Format, Charts or Analysis as they are
implemented. Internal grouping does not prescribe a visible menu category.
Future features need extension points now, while their implementations remain later work.
This document orders dependencies; it is not a claim that every item is built.

## Baseline and evidence

The basic graphical worksheet uses Spreader, DM32 program-header requirements,
and `/SHEETS47` saves. The user reports that the program is working well and the
system-menu problem appears repaired. Firmware/keymap, tested binary hash,
heap/stack measurements and battery current were not supplied. Preserve that
feedback as an observation rather than a complete hardware qualification.

Keep version **0.1.0** for this development increment. Do not silently enlarge
the worksheet or replace the working storage format while adding features.

## Dependency order

```mermaid
flowchart TD
    A[Atomic edits, revisions, bounded undo/redo] --> B[Bulk edits and complete row/column operations]
    A --> C[Shared menu pages and action routing]
    B --> D[Worksheet metadata: widths, alignment, formats]
    D --> E[Named workbook identity and versioned persistence]
    E --> F[CSV/TSV import and export]
    B --> G[Function registry, formula categories and help]
    C --> G
    C --> H[Future offsheet tool views]
    E --> H
    G --> H
```

| Order | Shared foundation | What it enables | Acceptance gate |
| --- | --- | --- | --- |
| 1, this increment | One edit publication path, unique state revisions, bounded undo/redo, menu page/action definitions | Reversible edits across the application, correct saved indicator, extensible menus | Failed edit/undo/redo preserves workbook and history; undo/redo to saved state avoids unnecessary writes; memory bounded |
| 2 | Batch/range command contract, complete row/column insert/delete, cut/move, fill directions, explicit selection aftermath | Imports, replacement, sorting, larger edits | Each user operation is one transaction/undo step; references and formats move correctly; overlapping moves and bounds tested |
| 3 | Persistent worksheet display metadata and shared coordinate/viewport layout | Column widths, alignment, display precision and further number formats; later hidden rows/columns | Clipping and navigation remain correct; metadata participates in undo and serialization |
| 4 | Stable workbook identity, bounded file catalogue, named Save/Open/Save As; versioned schema and old-format migration | Multiple independent files and settings; later offsheet resources linked to a workbook | Failure preserves the selected workbook and last-good save; old 0.1 files open; every file stays under `/SHEETS47` |
| 5 | Bounded CSV/TSV parser/writer using the same batch edit path | Desktop interchange and imported worksheets | Quoting, delimiters, empty fields, locale, long/invalid input and write failures tested; failed import leaves the document unchanged |
| 6 | One function registry shared by validation, picker, help and tests; argument/domain/error rules | More arithmetic, logical, text and statistical functions actually implemented by pinned Spreader | Each exposed function has examples, edge/error cases and target dependency/size review; no parallel formula evaluator |
| 7 | Search/replace and sorting with defined range/mixed-value/reference behavior; filtering after visibility metadata exists | More complete onsheet workflows | One reversible command, predictable selection and formula results, bounded execution |
| Throughout | DM32 trials and measured memory, response time, power/resume and storage behavior | Safe capacity and performance decisions | Record artifact hash and device/firmware; keep target measurements distinct from host tests |

These are dependencies rather than a rigid prohibition on independent work.
The function-registry work can run before file/catalogue work when the editing
contract is stable. Capacity increases require measurements, not just another
constant. Workbook file deletion/retention remains subject to explicit deletion
approval; no new automatic cleanup is part of this plan.

## Function catalog increment

The user clarified that Spreader is the seed for its existing functions and
features. The current catalog enables its 82 names plus 25 scientific additions,
shared across validation, categorized menus and argument hints. Scientific
operations extend Spreader's evaluator; there is no second parser. The current
target is DM32, and scientific keys do not inherit C47/R47 operations.
See [the function reference](functions.md) and the current validation record.
Existing grid, input and source/history limits remain in place.

## First increment: reversible edits

All cell entry, clear, formatting, paste, fill and existing row changes publish
through the same workbook commit mechanism. A candidate is calculated before
the document or its history changes. Failed allocation or validation must leave
both undo and redo available exactly as they were.

The current state has a unique revision. Undo/redo restores that revision;
the separate mutation generation remains monotonic for observers. Saving marks
the current revision as saved. Undo back to that revision clears the dirty
asterisk without writing flash; redoing away makes it dirty again. A branch gets
a new revision, even if it happens to repeat some previous contents.

History retains **at most eight states** and **64 KiB of accounted source
payload** shared by undo and redo. Each retained entry holds cell source text,
formats and revision, not another calculated Spreader engine. Source accounting
includes vector capacity and string capacities conservatively, including inline
string capacity; it excludes allocator bookkeeping and the fixed history-entry
objects. This is not a total heap limit or a measured target heap figure.
Distant entries can be evicted to retain an immediate opposite action after a
large edit. A source state exceeding the budget cannot be retained, so an edit
or history operation requiring it is refused without changing the workbook.

History is RAM-only and remains available over normal suspend/resume. Opening
another document, NEW or DEMO clears it only after replacement succeeds. A failed
Open preserves history. Save preserves it. Cursor movement, editor cancellation,
and no-op edits do not create history. Undo affects committed cell contents and
formats, not the clipboard, an editor draft, or the current viewport. A future
metadata addition must participate in this same state/history contract.

From the worksheet, **`>>` → `>>` → UNDO / REDO** opens the history page. BACK
returns to its parent tools page; EXIT returns to the worksheet. INFO reports
retained counts and source payload. There is no history timer or idle redraw.

## Offsheets extension contract

Future offsheets may include charts/plots, analysis or solver tools, macros and
automation, and rich external workbook formats such as Excel/ODS. Their exact
scope, dependencies and feasibility still need decisions; an extension point is
not a promise to implement every advanced spreadsheet feature.

- `MenuPage` declares an ID, parent, internal section (`Onsheets` or `Offsheets`), title,
  and six labelled actions. The application routes registered actions; the
  renderer consumes the same labels. More/History are the first registered
  pages. Section values are engineering metadata and are never displayed as
  labels; the separate title and action labels are user-facing. Existing
  worksheet/file/range and editor-specific menus still retain
  their current paths and can be migrated as features need them.
- Future advanced tools will register implemented pages in this same system,
  using feature-specific names and appropriate user-facing menu placement.
  There will be no visible "Onsheets" or "Offsheets" category. Do not show empty
  feature placeholders or silently reinterpret an
  onsheet command when adding it. Back has one parent; EXIT has a predictable
  route back to the worksheet, with draft/save prompts when needed.
- A tool reads the portable workbook API and commits any result through a
  bounded transaction. It does not edit source vectors, engine internals or
  device files behind the application's back. Read-only chart views must not
  make the workbook dirty. Tools that retain input references need explicit
  behavior when source rows/columns move or disappear.
- A tool's graphical view uses the existing canvas/display adapter and event
  loop: no separate desktop GUI, background polling, blink or persistent timer.
  Views restore the worksheet on return and invalidate the LCD only as needed.
- Persistent tool resources will use stable workbook identity and versioned
  records under `/SHEETS47`; calculator firmware/C47 state is not a service.
  Large optional dependencies must be justified against flash/heap and licenses.

## Evidence for this increment

Host checks exercise numerical results, source/format restoration, undo/redo
branching, saved revisions, depth/byte limits, larger redo snapshots, failed
Save/Open, menu parents, and allocation failures during edit/undo/redo in both
C++ and project C allocation paths. Cross-linking checks DM32 metadata and SDK
section limits. Real DM32 undo/redo latency and free/largest heap must still be
checked before treating the new history policy as hardware-qualified.
