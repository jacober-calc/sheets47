SHEETS47
Scientific worksheet for the SwissMicros DM32
Version 0.1.0 - First pre-release
============================================================

Enter quantities, connect them with formulas, and examine the
results together. Sheets47 provides a visible worksheet with
107 function names, range commands, and undo/redo.

REQUIREMENTS
------------
SwissMicros DM32 with DMCP5 3.58 or later, a USB data cable,
and a computer. DM42 and DM42n are not supported by this release.

INSTALLATION
------------
1. Save your normal calculator state and back up the internal
   disk. Keep its normal DM32 .pg5 available for reloading.
2. Connect USB. In the normal calculator, select SETUP, File,
   Activate USB Disk.
3. Copy SHEETS47.pg5 from this package into /APPS on the
   calculator disk. Create /APPS if necessary. The manuals,
   pictures, and licenses can stay on your computer.
4. Safely eject the disk, then leave USB disk mode.
5. In the normal calculator select SETUP, System, Reset to
   DMCP menu. Choose Load program, select /APPS/SHEETS47.pg5,
   and press ENTER.

Sheets47 becomes the active calculator application. No separate
resource file is needed. For the normal calculator's USB and
loading procedures, consult the SwissMicros DM32 manual:
https://technical.swissmicros.com/dm32/doc/dm32_user_manual.html

FIRST CALCULATIONS
------------------
F1-F6 are the six keys directly below the display, left to
right. Their functions are shown above them. EXIT means ON/C.

1. Choose FILE, then DEMO. The total in D6 is 18.50.
2. The active cell starts at D2. Press 4 twice to select B2.
3. Press ENTER, backspace, 5, ENTER.
4. D2 becomes 12.50 and D6 becomes 23.50.
5. Choose FILE, SAVE. The unsaved-change asterisk disappears.

Choose FILE, NEW for an empty worksheet. Unsaved work requires
confirmation before it is replaced.

CONTROLS AT A GLANCE
-------------------
Worksheet   8 / 2             Move up / down.
            4 / 6            Move left / right.
            ENTER or 5       Edit the selected cell.
            FORM             Start a formula with =.
            RANGE            Start a rectangular selection.
            FORMAT           General / Fixed2 / Scientific.
            FILE             Save, Open, New, Demo, Setup.
            >>               Go To, row commands, Help, Info.
            >> then >>       Undo / Redo.
            EXIT             Return to the worksheet menu.

Editor      ENTER            Accept the entry and calculate.
            EXIT / CANCEL    Discard the draft.
            Backspace        Remove the preceding character.
            ABC              Letter/symbol palette; 8/2 banks.
            REF              Pick a cell; ENTER inserts it.
            FUNC             Categories, functions, hints.
            F4 / F5          Opening / closing parenthesis.
            SHIFT then F4    Comma between arguments.
            SHIFT then F5    Double quote for text arguments.

Digits and arithmetic keys enter values and operators in the
editor. Scientific functions are selected through FUNC.

FORMULAS
--------
Formulas begin with =. Use a decimal point and comma-separated
arguments. Text arguments use double quotes. Examples:

    =B2*C2                 Quantity times unit price.
    =SUM(D2:D4)            Total a range.
    =SQRT(3^2+4^2)         Hypotenuse: 5.
    =PI()*A2^2             Circle area from radius in A2.
    =SIN(RADIANS(30))      Approximately 0.5.

Angles use radians. RADIANS and DEGREES convert explicitly.
Relative references adjust when copied; $A$1 stays fixed.
A leading apostrophe forces text, for example '00123.
FUNC inserts NAME(, or NAME() for a function without arguments.

RANGES AND HISTORY
------------------
Choose RANGE, move to extend the rectangle, then COPY. Move
to the destination and choose RANGE, PASTE. FILLDN repeats the
top row down the selection. CLEAR asks before removal. FORMAT
in RANGE changes populated cells throughout the selection.
INSROW and DELROW are on the first >> page.

Undo/redo is reached with >>, >>. Up to eight steps are kept;
large sheets may retain fewer. History and clipboard are held
in memory and are not included in saved worksheets.

SAVING, POWER, AND RETURNING TO THE CALCULATOR
--------------------------------------------
FILE, SAVE retains the committed worksheet under /SHEETS47 on
the calculator disk. Back up that entire directory. The next
start opens the latest usable save. Older save generations
accumulate; check free disk space and retain backups.

SHIFT then EXIT requests power-off and attempts to save changed,
committed work. Finish your entry and save before a reset or
application change. An unaccepted draft is not saved to disk.

FILE, SETUP opens settings and USB access. SHIFT then 0 opens
the same path. To return to normal calculator operation, save,
open FILE, SETUP, System, return to the DMCP menu, and use Load
program to reload your normal DM32 .pg5.

VERSION 0.1.0 SCOPE
------------------
Worksheet: A1:Z256; at most 256 populated/calculated cells.
Input:     143 printable ASCII characters per cell.
Numbers:   IEEE 754 binary64; up to 17 significant input digits.
Functions: 107 names in eight categories, including aliases.
Formats:   General, two decimals, six-digit scientific.
Files:     One current workbook with versioned saves.

There is one worksheet. CSV, Excel/ODS interchange, named
workbooks, charts, and whole-row/column ranges are not provided.
Dates appear as serial numbers and times as fractions of a day.
The display uses capital-shaped glyphs; stored case is retained.

This is the first pre-release. Numerical and functional checks
have passed; complete physical DM32 qualification of this image
remains outstanding.

PACKAGE CONTENTS
----------------
SHEETS47.pg5                    Calculator application.
Sheets47-Operating-Guide.pdf    Illustrated operating guide.
FUNCTIONS.txt                  All 107 names and arguments.
screenshots/                   Application display captures.
media/                         Product overview and workflow.
LICENSE.txt                    Original Sheets47 MIT license.
THIRD-PARTY-NOTICES.txt         Component attribution and terms.
licenses/                      Complete retained license texts.
SHA256SUMS.txt                  File-integrity checksums.

PROJECT AND SUPPORT
-------------------
https://github.com/jacober-calc/sheets47
https://github.com/jacober-calc/sheets47/issues

When reporting a problem, include the application and DMCP5
versions, your input, and the result you observed.

Copyright (c) 2026 Eric James. Original Sheets47 material is
MIT licensed. Incorporated components retain their own terms.
Sheets47 is independent and is not manufacturer supported.
SwissMicros and DM32 identify their respective products/owners.
