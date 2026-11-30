// Original Sheets47 code, MIT license.
#include "number_format.hpp"

namespace sheets47 {
namespace {
// A decimal value as significant digits and the power of ten of the first one:
// value = 0.d1d2d3... x 10^point, i.e. digit i has place value 10^(point-1-i).
struct Decimal {
    bool negative = false;
    std::string digits;  // No leading zeros; empty means zero.
    int point = 0;
};

Decimal parse(std::string_view text) {
    Decimal d;
    size_t i = 0;
    if (i < text.size() && (text[i] == '-' || text[i] == '+')) d.negative = text[i++] == '-';
    int before_point = 0;
    bool fraction = false;
    for (; i < text.size() && text[i] != 'E' && text[i] != 'e'; ++i) {
        const char c = text[i];
        if (c == '.') {
            fraction = true;
        } else if (c >= '0' && c <= '9') {
            if (d.digits.empty() && c == '0') {
                if (fraction) --before_point;  // Leading zero after the point.
                continue;
            }
            d.digits += c;
            if (!fraction) ++before_point;
        }
    }
    int exponent = 0;
    bool exponent_negative = false;
    if (i < text.size()) ++i;  // 'E'
    if (i < text.size() && (text[i] == '-' || text[i] == '+')) exponent_negative = text[i++] == '-';
    for (; i < text.size() && text[i] >= '0' && text[i] <= '9'; ++i) exponent = exponent * 10 + (text[i] - '0');
    d.point = before_point + (exponent_negative ? -exponent : exponent);
    while (!d.digits.empty() && d.digits.back() == '0') d.digits.pop_back();
    return d;
}

// Keeps the first `keep` significant digits, rounding half away from zero.
void round_to(Decimal& d, int keep) {
    if (keep >= int(d.digits.size())) return;
    if (keep < 0) {
        d.digits.clear();
        return;
    }
    const bool up = d.digits[size_t(keep)] >= '5';
    d.digits.resize(size_t(keep));
    if (up) {
        int i = keep - 1;
        for (; i >= 0 && d.digits[size_t(i)] == '9'; --i) d.digits[size_t(i)] = '0';
        if (i >= 0) {
            ++d.digits[size_t(i)];
        } else {
            d.digits.insert(d.digits.begin(), '1');  // 9.99 -> 10.0: one more leading digit.
            ++d.point;
        }
    }
    while (!d.digits.empty() && d.digits.back() == '0') d.digits.pop_back();
}

char digit_at(const Decimal& d, int index) {
    return index >= 0 && index < int(d.digits.size()) ? d.digits[size_t(index)] : '0';
}
}  // namespace

std::string format_fixed2(std::string_view shortest) {
    auto d = parse(shortest);
    round_to(d, d.point + 2);
    std::string out;
    if (d.negative && !d.digits.empty()) out += '-';
    if (d.point <= 0) out += '0';
    for (int i = 0; i < d.point; ++i) out += digit_at(d, i);
    out += '.';
    out += digit_at(d, d.point);
    out += digit_at(d, d.point + 1);
    return out;
}

std::string format_scientific(std::string_view shortest) {
    auto d = parse(shortest);
    round_to(d, 6);
    std::string out;
    if (d.negative && !d.digits.empty()) out += '-';
    out += digit_at(d, 0);
    out += '.';
    for (int i = 1; i < 6; ++i) out += digit_at(d, i);
    const int exponent = d.digits.empty() ? 0 : d.point - 1;
    out += exponent < 0 ? "e-" : "e+";
    const int magnitude = exponent < 0 ? -exponent : exponent;
    if (magnitude < 10) out += '0';
    out += std::to_string(magnitude);
    return out;
}
}  // namespace sheets47
