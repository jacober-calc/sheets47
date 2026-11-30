// Original Sheets47 code, MIT license. Shared formula/menu catalog.
#pragma once
#include <cstddef>
#include <string_view>

namespace sheets47 {
enum class FunctionCategory { Math, Scientific, Statistics, Logic, Text, DateTime, Lookup, Information };
inline constexpr const char* FunctionCategories[]={"Math","Scientific","Statistics","Logic","Text","Date & Time","Lookup & Reference","Information"};
inline constexpr unsigned FunctionCategoryCount=sizeof(FunctionCategories)/sizeof(*FunctionCategories);
struct FunctionSpec {
    const char* name;
    FunctionCategory category;
    const char* signature;
    const char* hint;
};
inline constexpr FunctionSpec Functions[]={
    {"ABS",FunctionCategory::Math,"ABS(number)","Absolute value"},
    {"SQRT",FunctionCategory::Math,"SQRT(number)","Square root; number >= 0"},
    {"POWER",FunctionCategory::Math,"POWER(number,exponent)","Raise a number to a power"},
    {"INT",FunctionCategory::Math,"INT(number)","Round down to an integer"},
    {"TRUNC",FunctionCategory::Math,"TRUNC(number,[digits])","Truncate toward zero"},
    {"MOD",FunctionCategory::Math,"MOD(number,divisor)","Remainder with divisor sign"},
    {"SIGN",FunctionCategory::Math,"SIGN(number)","Return -1, 0 or 1"},
    {"ROUND",FunctionCategory::Math,"ROUND(number,digits)","Round to decimal places"},
    {"ROUNDUP",FunctionCategory::Math,"ROUNDUP(number,digits)","Round away from zero"},
    {"ROUNDDOWN",FunctionCategory::Math,"ROUNDDOWN(number,digits)","Round toward zero"},
    {"MROUND",FunctionCategory::Math,"MROUND(number,multiple)","Round to nearest multiple"},
    {"CEIL",FunctionCategory::Math,"CEIL(number,multiple)","Round up to a multiple"},
    {"FLOOR",FunctionCategory::Math,"FLOOR(number,multiple)","Round down to a multiple"},
    {"FACT",FunctionCategory::Math,"FACT(number)","Factorial; truncates, 0 to 170"},
    {"PI",FunctionCategory::Scientific,"PI()","Pi constant"},
    {"EXP",FunctionCategory::Scientific,"EXP(number)","e raised to a power"},
    {"LN",FunctionCategory::Scientific,"LN(number)","Natural logarithm; number > 0"},
    {"LOG",FunctionCategory::Scientific,"LOG(number,[base])","Logarithm; default base 10"},
    {"LOG10",FunctionCategory::Scientific,"LOG10(number)","Base 10 logarithm"},
    {"SIN",FunctionCategory::Scientific,"SIN(radians)","Sine; angle in radians"},
    {"COS",FunctionCategory::Scientific,"COS(radians)","Cosine; angle in radians"},
    {"TAN",FunctionCategory::Scientific,"TAN(radians)","Tangent; angle in radians"},
    {"ASIN",FunctionCategory::Scientific,"ASIN(number)","Inverse sine; returns radians"},
    {"ACOS",FunctionCategory::Scientific,"ACOS(number)","Inverse cosine; returns radians"},
    {"ATAN",FunctionCategory::Scientific,"ATAN(number)","Inverse tangent; returns radians"},
    {"ATAN2",FunctionCategory::Scientific,"ATAN2(x,y)","Angle of (x,y); returns radians"},
    {"SINH",FunctionCategory::Scientific,"SINH(number)","Hyperbolic sine"},
    {"COSH",FunctionCategory::Scientific,"COSH(number)","Hyperbolic cosine"},
    {"TANH",FunctionCategory::Scientific,"TANH(number)","Hyperbolic tangent"},
    {"ASINH",FunctionCategory::Scientific,"ASINH(number)","Inverse hyperbolic sine"},
    {"ACOSH",FunctionCategory::Scientific,"ACOSH(number)","Inverse hyperbolic cosine"},
    {"ATANH",FunctionCategory::Scientific,"ATANH(number)","Inverse hyperbolic tangent"},
    {"DEGREES",FunctionCategory::Scientific,"DEGREES(radians)","Convert radians to degrees"},
    {"RADIANS",FunctionCategory::Scientific,"RADIANS(degrees)","Convert degrees to radians"},
    {"SUM",FunctionCategory::Statistics,"SUM(value,...)","Sum numbers or ranges"},
    {"SUMIF",FunctionCategory::Statistics,"SUMIF(range,test,[sum_range])","Sum values matching a test"},
    {"AVERAGE",FunctionCategory::Statistics,"AVERAGE(value,...)","Arithmetic mean"},
    {"AVERAGEA",FunctionCategory::Statistics,"AVERAGEA(value,...)","Mean including text and logicals"},
    {"AVERAGEIF",FunctionCategory::Statistics,"AVERAGEIF(range,test,[values])","Mean of matching values"},
    {"MIN",FunctionCategory::Statistics,"MIN(value,...)","Smallest numeric value"},
    {"MINA",FunctionCategory::Statistics,"MINA(value,...)","Minimum including text/logicals"},
    {"MAX",FunctionCategory::Statistics,"MAX(value,...)","Largest numeric value"},
    {"MAXA",FunctionCategory::Statistics,"MAXA(value,...)","Maximum including text/logicals"},
    {"COUNT",FunctionCategory::Statistics,"COUNT(value,...)","Count numeric values"},
    {"COUNTA",FunctionCategory::Statistics,"COUNTA(value,...)","Count nonempty values"},
    {"STDEV.S",FunctionCategory::Statistics,"STDEV.S(value,...)","Sample standard deviation"},
    {"STDEV.P",FunctionCategory::Statistics,"STDEV.P(value,...)","Population standard deviation"},
    {"STDEV",FunctionCategory::Statistics,"STDEV(value,...)","Alias for STDEV.S"},
    {"STDEVP",FunctionCategory::Statistics,"STDEVP(value,...)","Alias for STDEV.P"},
    {"STDEVA",FunctionCategory::Statistics,"STDEVA(value,...)","Sample deviation incl. logicals"},
    {"STDEVPA",FunctionCategory::Statistics,"STDEVPA(value,...)","Population dev. incl. logicals"},
    {"IF",FunctionCategory::Logic,"IF(test,if_true,if_false)","Choose a value by a test"},
    {"AND",FunctionCategory::Logic,"AND(value,...)","All arguments true"},
    {"OR",FunctionCategory::Logic,"OR(value,...)","Any argument true"},
    {"NOT",FunctionCategory::Logic,"NOT(value)","Reverse a logical value"},
    {"XOR",FunctionCategory::Logic,"XOR(value,...)","Odd number of true arguments"},
    {"SWITCH",FunctionCategory::Logic,"SWITCH(value,case,result,...)","Match cases; optional default"},
    {"CONCAT",FunctionCategory::Text,"CONCAT(text,...)","Join text and ranges"},
    {"CONCATENATE",FunctionCategory::Text,"CONCATENATE(text,...)","Join text arguments"},
    {"LEFT",FunctionCategory::Text,"LEFT(text,[count])","Characters from the start"},
    {"RIGHT",FunctionCategory::Text,"RIGHT(text,[count])","Characters from the end"},
    {"MID",FunctionCategory::Text,"MID(text,start,count)","Characters from a position"},
    {"LEN",FunctionCategory::Text,"LEN(text)","Number of characters"},
    {"FIND",FunctionCategory::Text,"FIND(find,text,[start])","Case-sensitive text position"},
    {"REPLACE",FunctionCategory::Text,"REPLACE(text,start,count,new)","Replace characters by position"},
    {"SUBSTITUTE",FunctionCategory::Text,"SUBSTITUTE(text,old,new,[n])","Replace matching text"},
    {"TRIM",FunctionCategory::Text,"TRIM(text)","Remove excess spaces"},
    {"UPPER",FunctionCategory::Text,"UPPER(text)","Convert to uppercase"},
    {"LOWER",FunctionCategory::Text,"LOWER(text)","Convert to lowercase"},
    {"DATE",FunctionCategory::DateTime,"DATE(year,month,day)","Build a date serial number"},
    {"DATEDIF",FunctionCategory::DateTime,"DATEDIF(start,end,unit)","Date difference; unit is text"},
    {"DAYS",FunctionCategory::DateTime,"DAYS(end,start)","Days between dates"},
    {"EDATE",FunctionCategory::DateTime,"EDATE(date,months)","Shift a date by months"},
    {"EOMONTH",FunctionCategory::DateTime,"EOMONTH(date,months)","Last day of shifted month"},
    {"DAY",FunctionCategory::DateTime,"DAY(date)","Day of month"},
    {"MONTH",FunctionCategory::DateTime,"MONTH(date)","Month number"},
    {"YEAR",FunctionCategory::DateTime,"YEAR(date)","Year number"},
    {"WEEKDAY",FunctionCategory::DateTime,"WEEKDAY(date,[type])","Day of week"},
    {"WEEKNUM",FunctionCategory::DateTime,"WEEKNUM(date,[type])","Week number"},
    {"ISOWEEKNUM",FunctionCategory::DateTime,"ISOWEEKNUM(date)","ISO week number"},
    {"TIME",FunctionCategory::DateTime,"TIME(hour,minute,second)","Build a fraction of a day"},
    {"HOUR",FunctionCategory::DateTime,"HOUR(time)","Hour component"},
    {"MINUTE",FunctionCategory::DateTime,"MINUTE(time)","Minute component"},
    {"SECOND",FunctionCategory::DateTime,"SECOND(time)","Second component"},
    {"TODAY",FunctionCategory::DateTime,"TODAY()","Current date at recalculation"},
    {"NOW",FunctionCategory::DateTime,"NOW()","Current date/time at recalc"},
    {"VLOOKUP",FunctionCategory::Lookup,"VLOOKUP(key,table,col,[approx])","Vertical lookup; FALSE = exact"},
    {"HLOOKUP",FunctionCategory::Lookup,"HLOOKUP(key,table,row,[approx])","Horizontal lookup; FALSE = exact"},
    {"INDEX",FunctionCategory::Lookup,"INDEX(range,row,[column])","Value at row/column in a range"},
    {"MATCH",FunctionCategory::Lookup,"MATCH(key,range,[type])","Position; type 0 = exact"},
    {"CHOOSE",FunctionCategory::Lookup,"CHOOSE(index,value,...)","Choose value by index"},
    {"ADDRESS",FunctionCategory::Lookup,"ADDRESS(row,col,[abs])","Cell address as text"},
    {"ROW",FunctionCategory::Lookup,"ROW([reference])","Row number of a reference"},
    {"COLUMN",FunctionCategory::Lookup,"COLUMN([reference])","Column number of a reference"},
    {"INDIRECT",FunctionCategory::Lookup,"INDIRECT(address)","Reference from address text"},
    {"TRANSPOSE",FunctionCategory::Lookup,"TRANSPOSE(range)","Swap rows and columns"},
    {"ISBLANK",FunctionCategory::Information,"ISBLANK(value)","Test for a blank cell"},
    {"ISNUMBER",FunctionCategory::Information,"ISNUMBER(value)","Test for a numeric value"},
    {"ISTEXT",FunctionCategory::Information,"ISTEXT(value)","Test for text"},
    {"ISNONTEXT",FunctionCategory::Information,"ISNONTEXT(value)","Test for non-text"},
    {"ISLOGICAL",FunctionCategory::Information,"ISLOGICAL(value)","Test for TRUE or FALSE"},
    {"ISERROR",FunctionCategory::Information,"ISERROR(value)","Test for any error"},
    {"ISERR",FunctionCategory::Information,"ISERR(value)","Test for error except #N/A"},
    {"ISNA",FunctionCategory::Information,"ISNA(value)","Test for #N/A"},
    {"ISEVEN",FunctionCategory::Information,"ISEVEN(number)","Test for an even integer"},
    {"ISODD",FunctionCategory::Information,"ISODD(number)","Test for an odd integer"},
    {"ERROR.TYPE",FunctionCategory::Information,"ERROR.TYPE(value)","Numeric code for an error"},
};
inline constexpr unsigned FunctionCount=sizeof(Functions)/sizeof(*Functions);
inline const FunctionSpec* find_function(std::string_view name) {
    for(const auto& fn:Functions)if(name==fn.name)return &fn;
    return nullptr;
}
inline unsigned function_count(FunctionCategory category) {
    unsigned count=0;for(const auto& fn:Functions)if(fn.category==category)++count;return count;
}
inline const FunctionSpec& category_function(FunctionCategory category,unsigned index) {
    for(const auto& fn:Functions)if(fn.category==category){if(!index--)return fn;}
    return Functions[0];
}
}
