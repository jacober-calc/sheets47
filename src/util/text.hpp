// Original Sheets47 code, MIT license.
#pragma once
#include <cstddef>
#include <string_view>

namespace sheets47 {
// Builds text in a fixed buffer, always NUL-terminated; output past the end is
// dropped, as snprintf would. It replaces printf-family formatting, whose
// support code (with floating point) costs about 24 KiB of flash on the device.
class TextWriter {
public:
    template <size_t N>
    explicit TextWriter(char (&buffer)[N]) : TextWriter(buffer, N) {}
    TextWriter(char* buffer, size_t size) : buffer_(buffer), size_(size) {
        if (size_) buffer_[0] = 0;
    }

    TextWriter& text(std::string_view value) {
        for (char c : value) put(c);
        return *this;
    }
    TextWriter& text(const char* value) { return value ? text(std::string_view(value)) : *this; }

    // Decimal integer, zero-padded on the left to at least `width` digits.
    TextWriter& number(long long value, unsigned width = 0) {
        unsigned long long magnitude = value < 0 ? 0ull - static_cast<unsigned long long>(value)
                                                 : static_cast<unsigned long long>(value);
        char digits[24];
        unsigned count = 0;
        do {
            digits[count++] = char('0' + magnitude % 10);
            magnitude /= 10;
        } while (magnitude);
        while (count < width && count < sizeof digits) digits[count++] = '0';
        if (value < 0) put('-');
        while (count) put(digits[--count]);
        return *this;
    }

    const char* c_str() const { return buffer_; }
    std::string_view view() const { return {buffer_, length_}; }

private:
    void put(char c) {
        if (length_ + 1 >= size_) return;
        buffer_[length_++] = c;
        buffer_[length_] = 0;
    }

    char* buffer_;
    size_t size_;
    size_t length_ = 0;
};
}  // namespace sheets47
