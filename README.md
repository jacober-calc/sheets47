# Sheets47

**Scientific worksheet for the SwissMicros DM32**

Version 0.1.0 · First pre-release

![Sheets47: a scientific worksheet for the DM32](docs/media/sheets47-cover.png)

Sheets47 brings a visible, editable worksheet to the DM32. Enter quantities,
relate them with formulas, and examine the results together. Change an input
and its dependent results recalculate. The worksheet suits small engineering
calculations, laboratory tables, estimates, and the exploration of numerical
relationships.

Six labels along the foot of the display identify the current softkey commands.
The grid, formula line, and selection remain the basis of operation throughout.

[Download](https://github.com/jacober-calc/sheets47/releases) ·
[Getting started](pkg/README.txt) ·
[Operating guide](pkg/Sheets47-Operating-Guide.pdf) ·
[107-function reference](docs/functions.md)

## Capabilities

- A scrolling worksheet with column letters, row numbers, and rectangular selections.
- Numbers, text, formulas, relative and absolute references, and automatic recalculation.
- **107 function names in eight categories**, with argument hints at the point of entry.
- Copy, paste, fill down, row insertion and deletion, and undo/redo.
- General, two-decimal, and scientific display formats.
- Save and reopen, with recovery from an earlier usable save when necessary.
- An included demonstration worksheet and on-screen help.

![Worksheet and formula entry](docs/media/sheets47-workflow.png)

*Actual application display output, enlarged without smoothing. These are screen
captures, not photographs of a calculator.*

## Installation

You will need a **DM32 with DMCP5 3.58 or later**, a USB data cable, and a computer.
This package contains the standalone application `SHEETS47.pg5`. No separate
resource file is required. DM42 and DM42n are outside the scope of this release.

1. Save your normal calculator state and back up its internal disk. Keep the
   normal DM32 calculator `.pg5` available for reloading.
2. Download **Sheets47-0.1.0.zip** from [Releases](https://github.com/jacober-calc/sheets47/releases)
   and extract it on your computer.
3. Connect the DM32 by USB. In the normal calculator, select
   **SETUP → File → Activate USB Disk**.
4. Copy **SHEETS47.pg5** into **`/APPS`** on the calculator disk; create that
   directory if necessary. The manuals and pictures stay on your computer.
5. Safely eject the calculator disk, then leave USB disk mode.
6. Select **SETUP → System → Reset to DMCP menu**. Choose **Load program**,
   select **`/APPS/SHEETS47.pg5`**, and press **ENTER**.

This loads Sheets47 as the active calculator application. The loading and USB
procedures are described in the [SwissMicros DM32 manual](https://technical.swissmicros.com/dm32/doc/dm32_user_manual.html#_reset_to_dmcp_menu).

To return to the normal calculator, save your worksheet, open
**FILE → SETUP → System**, return to the DMCP menu, and use **Load program**
to reload your normal DM32 `.pg5`.

## Your first worksheet

Start with **FILE → DEMO**. The example lists quantities, unit prices, line
totals, and a total of **18.50**. Its active cell is D2, containing `=B2*C2`.

| Operation | Keys or command | Result |
| --- | --- | --- |
| Select the first quantity, B2 | `4`, `4` | The selection moves two columns left. |
| Edit its value | `ENTER`, backspace, `5`, `ENTER` | Quantity changes from 3 to 5. |
| Inspect the dependent results | Read D2 and D6 | The line total is **12.50**; the total is **23.50**. |
| Retain the worksheet | **FILE → SAVE** | The unsaved-change asterisk disappears. |

Use **FILE → NEW** for an empty worksheet. Replacing unsaved work asks for
confirmation. On a later start, Sheets47 opens the latest usable saved worksheet.

## Operating controls

**F1–F6** are the six keys directly below the display, numbered from left to right.
Press the key beneath the command you want. **EXIT** refers to the calculator's
ON/C key. Shifted entries below mean press SHIFT, then the following key.

| In the worksheet | Action |
| --- | --- |
| `8` / `2` | Move up / down. |
| `4` / `6` | Move left / right. |
| `ENTER`, `5`, or **EDIT** | Edit the selected cell. |
| **FORM** | Begin a formula with `=`. |
| **RANGE** | Anchor a rectangular selection; move to extend it. |
| **FORMAT** | Cycle General → Fixed2 → Scientific. |
| **FILE** | Save, open, new worksheet, demonstration, and settings. |
| **>>** | Go to a cell, insert/delete a row, help, and information. |
| **>> → >>** | Undo and redo. |
| **EXIT** | Clear the selection and return to the main worksheet menu. |

In the editor, the numeric keys enter digits. **ENTER** accepts the entry;
**EXIT** or **CANCEL** discards the draft. Backspace removes the preceding
character. The editor provides these entry aids:

| Editor command | Use |
| --- | --- |
| **ABC** | Insert letters and symbols. Use `8` / `2` to change banks; ENTER returns. |
| **REF** | Select a cell in the grid and press ENTER to insert its address. `:` and `$` are available here. |
| **FUNC** | Select a category, then a function. ENTER inserts its name and opening parenthesis. |
| **F4** / **F5** | Insert `(` / `)`. |
| **SHIFT, F4** / **SHIFT, F5** | Insert a comma / double quote. |

Arithmetic keys enter operators. Select square roots, logarithms, and other
scientific operations through **FUNC**. Their printed keypad legends do not
execute worksheet functions.

## Formulas

Formulas begin with `=`. Cell addresses combine a column letter with a row
number. A colon denotes a range, as in `A1:A6`. Use commas between arguments,
a decimal point in numbers, and double quotes around text arguments.

| Entry | Meaning or result |
| --- | --- |
| `=B2*C2` | Multiply the quantity in B2 by the price in C2. |
| `=SUM(D2:D4)` | Sum three line totals. |
| `=SQRT(3^2+4^2)` | Calculate a hypotenuse: **5**. |
| `=PI()*A2^2` | Calculate a circle's area from the radius in A2. |
| `=SIN(RADIANS(30))` | Sine of 30 degrees: approximately **0.5**. |
| `=AVERAGE(A1:A6)` | Mean of a set of observations. |
| `=IF(B2>0,"YES","NO")` | Return text according to a condition. |

Trigonometric arguments are in **radians**. Use `RADIANS` and `DEGREES` for
explicit conversion. Copying formulas adjusts relative references; `$A$1`
keeps both coordinates fixed. A leading apostrophe preserves an entry as text,
for example `'00123`.

The eight function categories are **Math**, **Scientific**, **Statistics**,
**Logic**, **Text**, **Date & Time**, **Lookup & Reference**, and **Information**.
The [function reference](docs/functions.md) lists all 107 names, including
compatibility aliases, with signatures and examples.

## Ranges, history, and display

Choose **RANGE**, extend the selection, then choose **COPY**. Move to the
destination and choose **RANGE → PASTE**. **FILLDN** repeats the top row of a
selection down its columns. **CLEAR** asks before removing cell contents.
**INSROW** and **DELROW** are on the first **>>** page.

Within RANGE, **FORMAT** applies to populated cells throughout the selection
and keeps the selection active. Display formats change the presentation of a
number, leaving its stored precision intact. Undo and redo restore cell values,
formulas, formats, and structural edits together.

Functions such as `TRANSPOSE` can produce a block of results. Edit or copy its
formula cell to work with the complete result; individual calculated children
cannot be edited independently. An occupied destination can produce `#SPILL!`.

## Saving and power

**FILE → SAVE** retains the committed worksheet and its view under **`/SHEETS47`**
on the calculator disk. Back up that entire directory to retain your work.
An asterisk beside the worksheet title marks unsaved changes.

**SHIFT, EXIT** requests power-off and attempts to save changed, committed work.
Finish an edit and use SAVE before changing applications or resetting the
calculator. An unaccepted draft, clipboard, and undo history remain in memory;
they are not part of the saved worksheet. **FILE → SETUP** provides access to
system settings and USB disk mode. **SHIFT, 0** opens the same settings path.

Saved generations accumulate. Keep backups and check free disk space. If saving
fails, the worksheet remains unsaved in memory; read the message and retry.

## Specifications and pre-release scope

| Item | Version 0.1.0 |
| --- | --- |
| Device | SwissMicros DM32; DMCP5 3.58 or later. |
| Worksheet addresses | A1 through Z256; 26 columns × 256 rows. |
| Working capacity | At most 256 populated/calculated cells. |
| Entry length | Up to 143 printable ASCII characters per cell. |
| Calculation | IEEE 754 binary64; up to 17 significant input digits. |
| Function catalog | 107 names in eight categories. |
| Number displays | General, two decimal places, six-digit scientific notation. |
| Edit history | Up to eight undo/redo steps; large sheets can retain fewer. |
| Storage | One current workbook, with versioned saves. |

This first pre-release supports a single worksheet. CSV, Excel/ODS interchange,
named workbooks, charts, and whole-column/whole-row references are not provided.
Dates display as serial numbers and times as fractions of a day. Text is ASCII;
the display uses capital-shaped glyphs while preserving stored letter case.

The current image has passed numerical and functional regression checks.
Complete physical DM32 qualification of this image remains outstanding.

## Documentation and license

The [release package](pkg/README.txt) includes a getting-started text, an
illustrated operating guide, a complete function listing, and screenshots.
See [Release history](CHANGELOG.md) for the scope of this edition.
The [detailed user guide](docs/user-guide.md) describes limits, error handling,
and recovery. Report application problems through
[Issues](https://github.com/jacober-calc/sheets47/issues), including the version,
DMCP5 version, input, and observed result.

Copyright © 2026 Eric James. Original Sheets47 software and documentation are
available under the [MIT license](LICENSE). Incorporated components retain
their own terms; see [Notices](NOTICE.md). Sheets47 is an independent
application and is not manufacturer supported. SwissMicros and DM32 identify
their respective products and owners.
