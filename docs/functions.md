# Functions

Sheets47 on DM32 offers 107 function names through FORM → FUNC (or EDIT → FUNC).
The menu and formula validation use the same catalog. All 82 names in the pinned
Spreader snapshot are reused; 25 math/scientific operations extend its normal
scalar-function system. Compatibility aliases count as separate names.

Select a category with UP/DOWN (or 8/2), press ENTER/OPEN, then select a function
and press ENTER/INSERT. Lists scroll automatically. The selected function shows
its argument signature and a short explanation. BACK/EXIT goes up one level
without discarding the editor draft. Insertion occurs at the editor cursor.

Use SHIFT then F4 for a comma and SHIFT then F5 for a double quote. Ordinary
F4/F5 insert parentheses. REF inserts cell addresses, and ABC provides letters
and other symbols. Digits and arithmetic operators work directly in the editor;
printed scientific key labels do not invoke spreadsheet functions.

In signatures, square brackets mark optional arguments and `...` means additional
arguments. Enter neither the brackets nor the ellipsis. Formula names are case
insensitive. Arguments use commas and decimal numbers use a dot. Text arguments
need double quotes, for example `=SUMIF(A1:A3,">1",B1:B3)`.

Scientific angles use radians and inverse functions return radians. Use
`RADIANS` and `DEGREES` explicitly. `ATAN2(x,y)` uses spreadsheet x,y argument
order. `LOG(number)` defaults to base 10; `LN` is the natural logarithm.
`FACT` truncates its nonnegative argument and accepts values below 171.
`TRUNC` truncates toward zero; negative digits truncate to tens, hundreds, etc.
Domain/overflow errors give `#NUM!`; division by zero gives `#DIV/0!`.

Dates are upstream serial numbers (1899-12-30 origin); time is a day fraction.
Display formatting currently remains General, Fixed2 or Scientific. NOW/TODAY
read the clock during workbook calculation, including reconstruction after Open
or undo/redo. They do not update while idle. No additional timer or disk write
is introduced. INDIRECT is bounded to A1:Z256. Array results such as TRANSPOSE
may spill into empty neighbors within the existing 256-cell limit; edit/clear
the formula at the beginning of the result range. Copy that formula to copy the
dynamic result. Partial copies/pastes that omit the owning formula are refused
without changing the worksheet or previous clipboard; static copies of result
children are not implemented.

The examples below are exercised against the application adapter and real
Spreader. They use A1:A3 = 1, 2, 3; B1:B3 = 10, 20, 30; Y255 blank.
TRANSPOSE is entered at E10 and produces 1, 2, 3 across E10:G10. These are host
checks; the current build still needs physical DM32 qualification.

## Math

| Function and arguments | Purpose | Example | Result |
| --- | --- | --- | --- |
| `ABS(number)` | Absolute value | `=ABS(-9)` | `9` |
| `SQRT(number)` | Square root; number >= 0 | `=SQRT(81)` | `9` |
| `POWER(number,exponent)` | Raise a number to a power | `=POWER(2,10)` | `1024` |
| `INT(number)` | Round down to an integer | `=INT(-1.2)` | `-2` |
| `TRUNC(number,[digits])` | Truncate toward zero | `=TRUNC(-1.29,1)` | `-1.2` |
| `MOD(number,divisor)` | Remainder with divisor sign | `=MOD(-3,2)` | `1` |
| `SIGN(number)` | Return -1, 0 or 1 | `=SIGN(-7)` | `-1` |
| `ROUND(number,digits)` | Round to decimal places | `=ROUND(9.125,2)` | `9.13` |
| `ROUNDUP(number,digits)` | Round away from zero | `=ROUNDUP(-1.21,1)` | `-1.3` |
| `ROUNDDOWN(number,digits)` | Round toward zero | `=ROUNDDOWN(-1.29,1)` | `-1.2` |
| `MROUND(number,multiple)` | Round to nearest multiple | `=MROUND(13,5)` | `15` |
| `CEIL(number,multiple)` | Round up to a multiple | `=CEIL(13,5)` | `15` |
| `FLOOR(number,multiple)` | Round down to a multiple | `=FLOOR(13,5)` | `10` |
| `FACT(number)` | Factorial; truncates, 0 to 170 | `=FACT(5.9)` | `120` |

## Scientific

| Function and arguments | Purpose | Example | Result |
| --- | --- | --- | --- |
| `PI()` | Pi constant | `=PI()` | `3.141592653589793` |
| `EXP(number)` | e raised to a power | `=EXP(1)` | `2.718281828459045` |
| `LN(number)` | Natural logarithm; number > 0 | `=LN(EXP(2))` | `2` |
| `LOG(number,[base])` | Logarithm; default base 10 | `=LOG(8,2)` | `3` |
| `LOG10(number)` | Base 10 logarithm | `=LOG10(1000)` | `3` |
| `SIN(radians)` | Sine; angle in radians | `=SIN(RADIANS(30))` | `0.5` |
| `COS(radians)` | Cosine; angle in radians | `=COS(PI())` | `-1` |
| `TAN(radians)` | Tangent; angle in radians | `=TAN(PI()/4)` | `1` |
| `ASIN(number)` | Inverse sine; returns radians | `=DEGREES(ASIN(0.5))` | `30` |
| `ACOS(number)` | Inverse cosine; returns radians | `=ACOS(1)` | `0` |
| `ATAN(number)` | Inverse tangent; returns radians | `=DEGREES(ATAN(1))` | `45` |
| `ATAN2(x,y)` | Angle of (x,y); returns radians | `=DEGREES(ATAN2(-1,1))` | `135` |
| `SINH(number)` | Hyperbolic sine | `=SINH(1)` | `1.1752011936438014` |
| `COSH(number)` | Hyperbolic cosine | `=COSH(1)` | `1.5430806348152437` |
| `TANH(number)` | Hyperbolic tangent | `=TANH(1)` | `0.7615941559557649` |
| `ASINH(number)` | Inverse hyperbolic sine | `=ASINH(1)` | `0.881373587019543` |
| `ACOSH(number)` | Inverse hyperbolic cosine | `=ACOSH(2)` | `1.3169578969248166` |
| `ATANH(number)` | Inverse hyperbolic tangent | `=ATANH(0.5)` | `0.5493061443340548` |
| `DEGREES(radians)` | Convert radians to degrees | `=DEGREES(PI())` | `180` |
| `RADIANS(degrees)` | Convert degrees to radians | `=RADIANS(180)` | `3.141592653589793` |

## Statistics

| Function and arguments | Purpose | Example | Result |
| --- | --- | --- | --- |
| `SUM(value,...)` | Sum numbers or ranges | `=SUM(A1:A3)` | `6` |
| `SUMIF(range,test,[sum_range])` | Sum values matching a test | `=SUMIF(A1:A3,">1",B1:B3)` | `50` |
| `AVERAGE(value,...)` | Arithmetic mean | `=AVERAGE(A1:A3)` | `2` |
| `AVERAGEA(value,...)` | Mean including text and logicals | `=AVERAGEA(1,TRUE,0)` | `0.6666666666666666` |
| `AVERAGEIF(range,test,[values])` | Mean of matching values | `=AVERAGEIF(A1:A3,">1",B1:B3)` | `25` |
| `MIN(value,...)` | Smallest numeric value | `=MIN(A1:A3)` | `1` |
| `MINA(value,...)` | Minimum including text/logicals | `=MINA(2,FALSE)` | `0` |
| `MAX(value,...)` | Largest numeric value | `=MAX(A1:A3)` | `3` |
| `MAXA(value,...)` | Maximum including text/logicals | `=MAXA(0,TRUE)` | `1` |
| `COUNT(value,...)` | Count numeric values | `=COUNT(A1:A3)` | `3` |
| `COUNTA(value,...)` | Count nonempty values | `=COUNTA(A1:A3,"text")` | `4` |
| `STDEV.S(value,...)` | Sample standard deviation | `=STDEV.S(A1:A3)` | `1` |
| `STDEV.P(value,...)` | Population standard deviation | `=STDEV.P(A1:A3)` | `0.816496580927726` |
| `STDEV(value,...)` | Alias for STDEV.S | `=STDEV(A1:A3)` | `1` |
| `STDEVP(value,...)` | Alias for STDEV.P | `=STDEVP(A1:A3)` | `0.816496580927726` |
| `STDEVA(value,...)` | Sample deviation incl. logicals | `=STDEVA(1,2,3)` | `1` |
| `STDEVPA(value,...)` | Population dev. incl. logicals | `=STDEVPA(1,2,3)` | `0.816496580927726` |

## Logic

| Function and arguments | Purpose | Example | Result |
| --- | --- | --- | --- |
| `IF(test,if_true,if_false)` | Choose a value by a test | `=IF(2>1,7,9)` | `7` |
| `AND(value,...)` | All arguments true | `=AND(TRUE,1)` | `TRUE` |
| `OR(value,...)` | Any argument true | `=OR(FALSE,TRUE)` | `TRUE` |
| `NOT(value)` | Reverse a logical value | `=NOT(FALSE)` | `TRUE` |
| `XOR(value,...)` | Odd number of true arguments | `=XOR(TRUE,FALSE)` | `TRUE` |
| `SWITCH(value,case,result,...)` | Match cases; optional default | `=SWITCH(2,1,"one",2,"two","other")` | `two` |

## Text

| Function and arguments | Purpose | Example | Result |
| --- | --- | --- | --- |
| `CONCAT(text,...)` | Join text and ranges | `=CONCAT("a",A1:A3)` | `a123` |
| `CONCATENATE(text,...)` | Join text arguments | `=CONCATENATE("a","b")` | `ab` |
| `LEFT(text,[count])` | Characters from the start | `=LEFT("abcd",2)` | `ab` |
| `RIGHT(text,[count])` | Characters from the end | `=RIGHT("abcd",2)` | `cd` |
| `MID(text,start,count)` | Characters from a position | `=MID("abcd",2,2)` | `bc` |
| `LEN(text)` | Number of characters | `=LEN("abcd")` | `4` |
| `FIND(find,text,[start])` | Case-sensitive text position | `=FIND("b","abcd")` | `2` |
| `REPLACE(text,start,count,new)` | Replace characters by position | `=REPLACE("abcd",2,2,"Z")` | `aZd` |
| `SUBSTITUTE(text,old,new,[n])` | Replace matching text | `=SUBSTITUTE("aba","a","x")` | `xbx` |
| `TRIM(text)` | Remove excess spaces | `=TRIM(" a   b ")` | `a b` |
| `UPPER(text)` | Convert to uppercase | `=UPPER("abc")` | `ABC` |
| `LOWER(text)` | Convert to lowercase | `=LOWER("ABC")` | `abc` |

## Date & Time

| Function and arguments | Purpose | Example | Result |
| --- | --- | --- | --- |
| `DATE(year,month,day)` | Build a date serial number | `=DATE(2024,1,1)` | `45292` |
| `DATEDIF(start,end,unit)` | Date difference; unit is text | `=DATEDIF(DATE(2024,1,1),DATE(2024,2,1),"D")` | `31` |
| `DAYS(end,start)` | Days between dates | `=DAYS(DATE(2024,2,1),DATE(2024,1,1))` | `31` |
| `EDATE(date,months)` | Shift a date by months | `=EDATE(DATE(2024,1,1),1)` | `45323` |
| `EOMONTH(date,months)` | Last day of shifted month | `=EOMONTH(DATE(2024,1,1),1)` | `45351` |
| `DAY(date)` | Day of month | `=DAY(DATE(2024,2,29))` | `29` |
| `MONTH(date)` | Month number | `=MONTH(DATE(2024,2,29))` | `2` |
| `YEAR(date)` | Year number | `=YEAR(DATE(2024,2,29))` | `2024` |
| `WEEKDAY(date,[type])` | Day of week | `=WEEKDAY(DATE(2024,1,1),2)` | `1` |
| `WEEKNUM(date,[type])` | Week number | `=WEEKNUM(DATE(2024,1,1),2)` | `1` |
| `ISOWEEKNUM(date)` | ISO week number | `=ISOWEEKNUM(DATE(2024,1,1))` | `1` |
| `TIME(hour,minute,second)` | Build a fraction of a day | `=TIME(12,0,0)` | `0.5` |
| `HOUR(time)` | Hour component | `=HOUR(TIME(12,34,56))` | `12` |
| `MINUTE(time)` | Minute component | `=MINUTE(TIME(12,34,56))` | `34` |
| `SECOND(time)` | Second component | `=SECOND(TIME(12,34,56))` | `56` |
| `TODAY()` | Current date at recalculation | `=YEAR(TODAY())>=2020` | `TRUE` |
| `NOW()` | Current date/time at recalc | `=NOW()>=TODAY()` | `TRUE` |

## Lookup & Reference

| Function and arguments | Purpose | Example | Result |
| --- | --- | --- | --- |
| `VLOOKUP(key,table,col,[approx])` | Vertical lookup; FALSE = exact | `=VLOOKUP(2,A1:B3,2,FALSE)` | `20` |
| `HLOOKUP(key,table,row,[approx])` | Horizontal lookup; FALSE = exact | `=HLOOKUP(10,A1:B3,2,FALSE)` | `20` |
| `INDEX(range,row,[column])` | Value at row/column in a range | `=INDEX(A1:B3,2,2)` | `20` |
| `MATCH(key,range,[type])` | Position; type 0 = exact | `=MATCH(2,A1:A3,0)` | `2` |
| `CHOOSE(index,value,...)` | Choose value by index | `=CHOOSE(2,"a","b")` | `b` |
| `ADDRESS(row,col,[abs])` | Cell address as text | `=ADDRESS(2,2)` | `$B$2` |
| `ROW([reference])` | Row number of a reference | `=ROW(A3)` | `3` |
| `COLUMN([reference])` | Column number of a reference | `=COLUMN(B1)` | `2` |
| `INDIRECT(address)` | Reference from address text | `=INDIRECT("B2")` | `20` |
| `TRANSPOSE(range)` | Swap rows and columns | `=TRANSPOSE(A1:A3)` | `1` |

## Information

| Function and arguments | Purpose | Example | Result |
| --- | --- | --- | --- |
| `ISBLANK(value)` | Test for a blank cell | `=ISBLANK(Y255)` | `TRUE` |
| `ISNUMBER(value)` | Test for a numeric value | `=ISNUMBER(1)` | `TRUE` |
| `ISTEXT(value)` | Test for text | `=ISTEXT("abc")` | `TRUE` |
| `ISNONTEXT(value)` | Test for non-text | `=ISNONTEXT(1)` | `TRUE` |
| `ISLOGICAL(value)` | Test for TRUE or FALSE | `=ISLOGICAL(TRUE)` | `TRUE` |
| `ISERROR(value)` | Test for any error | `=ISERROR(1/0)` | `TRUE` |
| `ISERR(value)` | Test for error except #N/A | `=ISERR(1/0)` | `TRUE` |
| `ISNA(value)` | Test for #N/A | `=ISNA(MATCH(9,A1:A3,0))` | `TRUE` |
| `ISEVEN(number)` | Test for an even integer | `=ISEVEN(4)` | `TRUE` |
| `ISODD(number)` | Test for an odd integer | `=ISODD(3)` | `TRUE` |
| `ERROR.TYPE(value)` | Numeric code for an error | `=ERROR.TYPE(1/0)` | `2` |
