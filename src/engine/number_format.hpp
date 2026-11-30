// Original Sheets47 code, MIT license.
#pragma once
#include <string>
#include <string_view>

namespace sheets47 {
// Fixed2 ("%.2f" layout) and Scientific ("%.5e" layout) text for a number,
// given Spreader's shortest round-trip decimal for it (for example "18.5",
// "0.000123" or "1.2345678901234568E23"). Rounding is half away from zero on
// that decimal, as spreadsheets display it, so 2.675 shows as 2.68; printf
// rounded the binary value and showed 2.67. A result that rounds to zero is
// shown without a minus sign.
std::string format_fixed2(std::string_view shortest);
std::string format_scientific(std::string_view shortest);
}  // namespace sheets47
