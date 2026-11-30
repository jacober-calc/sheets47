# sheets47 0.1.0: first-version guide

This is the first functional implementation, for standalone DMCP5 operation on
the DM32. The "47" name refers only to its layout resemblance to C47/R47.
The same commands, renderer, and Spreader backend can be exercised on a host.
Read the validation record for the current build's DM32 test status.

## Program and user files

Program: `sheets47.pg5`. Version: `0.1.0`. Own saved workbook, viewport, and cell
format information live under `/SHEETS47` at the calculator disk root. There is
no separate QSPI resource package and no C47/R47 runtime dependency.

The current `.pg5` header explicitly requires the **DM32** system keymap
(`0x32334d44`), matching the native DM32 application. It no longer accepts any
keymap via a wildcard. DM42n support would require separate work and validation. The change does not replace the device's installed keymap.

Use the supported DMCP5 program-loading procedure after backing up the device
and retaining the normal calculator program and a known restoration procedure.
This build requires DMCP5 3.58 or later (interface 3.18). No tool in this
repository uploads software or changes calculator firmware automatically.
This guide intentionally does not instruct users to bypass loader warnings.

## Worksheet and entry

On startup, the app attempts to open the latest valid saved workbook. With no
save, it opens an empty worksheet. FILE → DEMO loads the sample budget: change
quantity B2 and watch the line total and SUM change. The demo is unsaved until
Save succeeds. Replacing unsaved work requires an explicit on-screen confirmation.

Navigation uses UP/DOWN or numeric 8/2 for rows, and 4/6 for columns. ENTER or 5
starts editing the current cell; F1 EDIT does the same. Numeric keys enter digits
while editing. Typing 8 in worksheet navigation moves; typing 8 in EDIT inserts
8. The physical SWAP and RDN positions also provide left/right editor movement
through their DMCP key codes; actual overlays require hardware verification.

- ENTER commits an edit and recalculates. EXIT/F6 cancels the draft.
- FORM starts a formula with `=`. Ordinary entry accepts numbers or text.
  An entry is a number when it is a plain decimal (optional sign, digits,
  decimal point, `E` exponent and surrounding spaces); anything else, such as
  `0x10`, is stored as text. Numbers longer than 17 significant digits keep
  the leading 17, in formulas as well as in plain entries.
- A leading apostrophe forces text, useful for `00123` or literal formula text.
- EDIT → ABC opens an on-screen letter/symbol palette. UP/DOWN or 8/2 changes
  banks; F1–F6 inserts the displayed character. ENTER returns to the editor.
- REF lets you navigate the grid and insert a cell address with ENTER. Return
  to REF for another endpoint when constructing a range; `:` and `$` are also
  available from the symbol palette.
- FUNC opens function categories. UP/DOWN or 8/2 selects a category; ENTER or
  OPEN enters it. Select a function and press ENTER or INSERT. The list scrolls
  and shows the selected function's arguments and a short explanation. BACK/EXIT
  returns one level, preserving your draft. Insertion adds `NAME(`, or `NAME()`
  for functions without arguments, at the current editor position.
- In the editor, SHIFT then F4 inserts a comma between arguments; SHIFT then F5
  inserts a double quote for text arguments. The softkey labels show these
  choices while SHIFT is active. F4/F5 normally insert `(` and `)`.
- Physical digit and arithmetic keys enter numbers/operators while editing.
  Printed scientific labels do not invoke functions: use FUNC for square roots,
  trigonometry and other functions.
- GO TO under `>>` accepts a cell address, then returns to the worksheet.

Text is ASCII in this version; UPPER, LOWER and case-insensitive matching
change only the letters A-Z and a-z. The original bitmap renderer displays lowercase
letters using uppercase glyphs while preserving stored case. Long cell contents
are abbreviated in the grid; open the editor to inspect or change the source.
There is no blinking cursor and no continuously updating clock.

## Range and row commands

RANGE starts a selection at the current cell. Move to extend the rectangle.
COPY captures its contents at that moment. Move to the destination, then PASTE
from the range menu. Relative references shift and absolute references remain
fixed according to Spreader. Empty cells in the copied rectangle clear the
corresponding destination. The clipboard is RAM-only.

FILLDN copies the top row's formulas/values down the selected columns. INSROW
and DELROW under `>>` insert a row above, or remove, the active row; DELROW
asks for confirmation. CLEAR requests confirmation before removing selected
cell contents. Row operations rewrite formulas through Spreader; deleting
referenced cells can leave a visible `#REF!` error. Inserting with an occupied
last row is refused.

FORMAT cycles populated cells through General, Fixed2, and Scientific. On the
worksheet it changes the active cell. In RANGE it changes every populated cell
in the selection to the format after the active cell's one, and the selection
stays so that pressing FORMAT again keeps cycling; each press is one undo step.
Formats change display, not stored numeric precision. Fixed2 shows two decimals
and Scientific six significant digits (`1.23457e+04`). Both round the number's
shortest decimal half away from zero, as spreadsheets do, so 2.675 shows as
2.68. Digits beyond the 17th significant one show as zeros, and a value that
rounds to zero shows no minus sign. Blank-cell formats and column resizing are
not implemented. Row/column headings and the active selection remain visible
around the grid, with six contextual softkeys at the bottom.

## Undo and redo

From the worksheet use **`>>` → `>>` → UNDO / REDO**. BACK returns to the parent
tools page; EXIT returns to the worksheet. Cell commits, formatting, paste,
fill, clear and row changes share the same history. Undo restores formulas and
formats as well as values. It leaves your viewport and clipboard alone.

History keeps up to eight prior/future states within a shared 64 KiB source
payload budget. Large sheets may retain fewer steps; distant states are evicted
first. An allocation failure leaves the current worksheet and its history intact.
History lives in RAM and survives normal suspend/resume, but is not saved to disk.
NEW, DEMO and successful OPEN start a new history; a failed OPEN does not.

Save preserves history. Undo or redo back to the saved state removes the dirty
asterisk without another disk write. Undo away from it makes the sheet unsaved.
No-op edits, cursor movement and cancelling an editor draft add no history.
INFO shows undo/redo counts and accounted history source size.

## Functions and limits

This first version deliberately bounds the working set: A1:Z256, at most 256
populated/source cells, input length at most 143 ASCII characters, and parenthesis
nesting at most 12. These are conservative implementation bounds, not measured
hardware capacity promises. Calculated spill output is also checked against the
cell/grid bounds. Whole-row/column ranges, additional sheets, external references,
arrays entered with braces and named ranges are not exposed.

The Functions menu offers **107 function names**: all 82 names from the pinned
Spreader source, plus 25 math/scientific additions registered in the same engine.
Categories are Math, Scientific, Statistics, Logic, Text, Date & Time,
Lookup & Reference, and Information. [Function reference](functions.md) lists
arguments and independently checked examples for every entry. Some upstream
names, such as STDEV/STDEV.S, are compatibility aliases.

Scientific basics include ABS, SQRT, POWER, EXP, LN, LOG, LOG10, PI, ordinary
and inverse trigonometry, hyperbolic functions and inverses, DEGREES, RADIANS,
FACT and TRUNC. Trigonometry uses **radians**, and inverse functions return radians.
For degrees use `=SIN(RADIANS(30))` or `=DEGREES(ASIN(0.5))`. `ATAN2(x,y)` uses
spreadsheet argument order. Domain and overflow errors appear as `#NUM!`;
division by zero appears as `#DIV/0!`. Calculations use binary64.

Dates display as serial numbers and times as fractions of a day; date/time
number formatting is not implemented yet. NOW/TODAY read the clock when the
workbook is calculated (including edits, Open and undo/redo); there is no idle
clock polling or periodic recalculation. A clock-read failure produces `#NUM!`.
INDIRECT resolves reference text within A1:Z256 and reports `#REF!` outside it.

TRANSPOSE and other bounded array results may fill neighboring cells. Edit or
clear the formula at the start of the result range. Dependent output cells
cannot be edited separately and are regenerated from the formula on Open and
undo/redo. Occupied output produces `#SPILL!`. Output must fit the existing grid
and 256 calculated-cell limit; oversized edits are refused without changing
the worksheet. Copy the formula cell to copy a dynamic result. Copying or pasting into
part of a result range without its formula cell is refused, preserving the
worksheet and previous clipboard; copying calculated children as static values
is not implemented.

Financial functions, Excel/ODS, CSV/TSV, and workbook-name selection remain
future work. The [feature roadmap](feature-roadmap.md) records those items.

## Save, power, and recovery

FILE → SAVE writes the current committed workbook and viewport. The asterisk
marks unsaved workbook changes. OPEN, NEW, and DEMO ask before discarding unsaved
work. Version 0.1.0 manages one current workbook; it does not yet offer multiple
named workbooks or an automatic old-generation retention policy.

Each Save creates a new `Bnnnnnnn.S47` generation and verifies its bytes, then
updates one of `HEAD0.S47` and `HEAD1.S47`. The previous head/generation is kept.
Open validates checksums, every cell record and the calculated results, and can
fall back to an earlier valid generation; it reports "Recovered previous valid
save" when it does. Save applies the same checks before choosing which previous
head to preserve. If memory runs out during these checks, the operation stops
and keeps the current worksheet; Open does not substitute an older generation
because of memory pressure. Opening needs no disk write access; the first Save
creates `/SHEETS47`.
No application command deletes a file. Generations accumulate: keep backups and
manage space deliberately. Storage failures leave the RAM workbook unsaved.
This protocol has host failure tests, not a hardware power-loss guarantee.

SHIFT+EXIT requests normal power-off. If the committed workbook changed, the app
attempts a Save before sleep. Draft editor text remains in RAM for normal resume,
but is not committed or saved automatically. Reset or loss of RAM can lose a
draft. Cursor-only activity does not trigger an automatic disk write.
The app sleeps while idle and refreshes only changed LCD rows after user-visible
changes, with a full restoration on wake or return from a platform menu.

FILE → SETUP, SHIFT+0, or the firmware Setup event opens the platform settings
path after attempting to save dirty work. The USB entry opens DMCP5's USB menu,
including USB disk access and serial-console controls. System and DMCP menus
are supplied by the installed firmware. If saving fails, CONTINUE opens settings
without saving; CANCEL returns to the worksheet. SETUP/USB can reset the app, so continuing can lose
unsaved data. Finish or cancel an edit, and answer any open question, first. All file handles are closed before
USB disk or system menus; no background writes occur while those menus run.
Write access is enabled only for directory creation and file writes, then the
previous firmware protection is restored. Failures identify the operation and
firmware error code. Unmapped key presses clear SHIFT and display their key code;
use FILE → SETUP and record that code if the keyboard shortcut still fails.
Leaving for the usual calculator program uses the DMCP platform procedures.
A clean-reset startup skips automatic loading and lets FILE → OPEN restore work.

The initial DM32 user test confirmed the worksheet/demo but found storage/menu
failures; the [repair notes](changes/0.1.0-storage-menu-fix.md) describe the fix.
On 21 November the user reported that the application works well and the menu
problem appears repaired. The undo/redo increment and DMCP5 3.58 menu integration
still need their own DM32 trial. Physical power, USB, keymap, and filesystem
behavior must still be verified on each device/firmware combination. Battery savings are a design goal
supported by sleep/refresh behavior, not a measured battery-life claim.
