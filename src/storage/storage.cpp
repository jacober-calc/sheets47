// Original Sheets47 code, MIT license. Append-only generations; no unlink/rename.
#include "storage.hpp"
#include "util/text.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <stdexcept>
#include <string_view>

namespace sheets47 {
namespace {
using Bytes = std::vector<uint8_t>;

// File layout (little-endian), version 1:
//   "S47W" u16 version u16 flags u32 generation u16 count
//   u16 active.row u8 active.col u16 top u8 left            (20-byte header)
//   count x { u16 row u8 col u8 format u16 length bytes[length] }
//   u32 CRC-32 of everything before it
// A head file is "S47H" u32 generation u32 CRC-32 (12 bytes).
constexpr size_t MaxFile = 65536, HeaderBytes = 20, RecordHeaderBytes = 6, CrcBytes = 4, HeadBytes = 12;
constexpr uint16_t FormatVersion = 1;
constexpr uint32_t MaxGeneration = 9999999;  // Bnnnnnnn.S47 stays an 8.3 name.
constexpr unsigned ProbeLimit = 1024;
constexpr const char* Head0 = "HEAD0.S47";
constexpr const char* Head1 = "HEAD1.S47";

void u16(Bytes& out, uint16_t v) {
    out.push_back(uint8_t(v));
    out.push_back(uint8_t(v >> 8));
}
void u32(Bytes& out, uint32_t v) {
    u16(out, uint16_t(v));
    u16(out, uint16_t(v >> 16));
}
uint16_t get16(const Bytes& b, size_t p) {
    if (p + 2 > b.size()) throw std::runtime_error("Truncated workbook");
    return uint16_t(b[p] | uint16_t(b[p + 1]) << 8);
}
uint32_t get32(const Bytes& b, size_t p) { return get16(b, p) | uint32_t(get16(b, p + 2)) << 16; }
void checksum(Bytes& out) { u32(out, crc32(out.data(), out.size())); }
bool checked(const Bytes& b, const char* magic, size_t minimum) {
    return b.size() >= minimum && std::memcmp(b.data(), magic, 4) == 0 &&
           get32(b, b.size() - CrcBytes) == crc32(b.data(), b.size() - CrcBytes);
}
std::string file_name(uint32_t n) {
    char name[16];
    TextWriter(name).text("B").number(n, 7).text(".S47");
    return name;
}

Bytes encode(const Workbook& workbook, const ViewState& view, uint32_t n) {
    const auto& records = workbook.records();
    size_t size = HeaderBytes + CrcBytes;
    for (const auto& r : records) size += RecordHeaderBytes + r.input.size();
    Bytes b;
    b.reserve(size);
    b.insert(b.end(), {'S', '4', '7', 'W'});
    u16(b, FormatVersion);
    u16(b, 0);
    u32(b, n);
    u16(b, uint16_t(records.size()));
    u16(b, view.active.row);
    b.push_back(view.active.col);
    u16(b, view.top);
    b.push_back(view.left);
    for (const auto& r : records) {
        u16(b, r.cell.row);
        b.push_back(r.cell.col);
        b.push_back(uint8_t(r.format));
        u16(b, uint16_t(r.input.size()));
        b.insert(b.end(), r.input.begin(), r.input.end());
    }
    checksum(b);
    return b;
}

// Checks the persisted fields using Workbook's per-record rule. The decoded
// records must also rebuild successfully before a generation is considered valid.
void parse(const Bytes& b, uint32_t expected, ViewState& view, std::vector<Record>& records) {
    if (!checked(b, "S47W", HeaderBytes + CrcBytes) || get16(b, 4) != FormatVersion || get16(b, 6) != 0 ||
        get32(b, 8) != expected)
        throw std::runtime_error("Unsupported or corrupt workbook");
    const unsigned count = get16(b, 12);
    if (count > MaxCells) throw std::runtime_error("Too many cells in workbook");
    view.active = {get16(b, 14), b[16]};
    view.top = get16(b, 17);
    view.left = b[19];
    if (view.active.row >= MaxRows || view.active.col >= MaxCols || view.top >= MaxRows || view.left >= MaxCols)
        throw std::runtime_error("Invalid saved viewport");
    std::vector<uint16_t> keys;
    keys.reserve(count);
    records.reserve(count);
    const size_t end = b.size() - CrcBytes;
    size_t p = HeaderBytes;
    for (unsigned i = 0; i < count; ++i) {
        if (p + RecordHeaderBytes > end) throw std::runtime_error("Truncated cell record");
        const Cell cell{get16(b, p), b[p + 2]};
        const auto format = Format(b[p + 3]);
        const unsigned length = get16(b, p + 4);
        p += RecordHeaderBytes;
        if (length > MaxInput || p + length > end) throw std::runtime_error("Invalid cell length");
        const std::string_view input(reinterpret_cast<const char*>(b.data() + p), length);
        p += length;
        if (!acceptable(cell, format, input)) throw std::runtime_error("Invalid cell record");
        keys.push_back(uint16_t(cell.row * MaxCols + cell.col));
        records.push_back({cell, format, std::string(input)});
    }
    if (p != end) throw std::runtime_error("Unexpected workbook bytes");
    std::sort(keys.begin(), keys.end());
    if (std::adjacent_find(keys.begin(), keys.end()) != keys.end())
        throw std::runtime_error("Duplicate cell in workbook");
}
}  // namespace

uint32_t crc32(const uint8_t* data, size_t size) {
    // Bitwise CRC-32 (IEEE): no 1 KiB table in flash; files are at most 64 KiB.
    uint32_t crc = ~0u;
    for (size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

bool Storage::fail(const char* error) {
    TextWriter(error_).text(error);
    return false;
}

// A read failure reports the adapter's operation and firmware code when it has one.
bool Storage::fail_io(const char* fallback) {
    const char* detail = files_.error();
    return fail(detail && detail[0] ? detail : fallback);
}

bool Storage::save(const Workbook& workbook, const ViewState& view) {
    try {
        error_[0] = 0;
        if (!files_.prepare()) return fail(files_.error() ? files_.error() : "Storage unavailable; worksheet is still unsaved");
        bool io_error = false;
        auto head = [&](const char* name) -> uint32_t {
            Bytes b;
            const auto result = files_.read(name, b, 64);
            if (result == ReadResult::Missing) return 0;
            if (result == ReadResult::Error) {
                if (!io_error) fail_io("Cannot read save headers; save aborted");
                io_error = true;
                return 0;
            }
            if (result != ReadResult::Ok || b.size() != HeadBytes || !checked(b, "S47H", HeadBytes)) return 0;
            const auto n = get32(b, 4);
            return n > 0 && n <= MaxGeneration ? n : 0;
        };
        const auto a = head(Head0), b = head(Head1);
        if (io_error) return false;
        auto valid_generation = [&](uint32_t version) {
            if (!version) return false;
            Bytes bytes;
            const auto read = files_.read(file_name(version), bytes, MaxFile);
            if (read == ReadResult::Error) {
                if (!io_error) fail_io("Cannot validate prior save; save aborted");
                io_error = true;
            }
            if (read != ReadResult::Ok) return false;
            try {
                ViewState candidate;
                std::vector<Record> records;
                parse(bytes, version, candidate, records);
                Workbook prior;
                if (prior.replace(records)) return true;
                if (prior.memory_failure()) throw std::bad_alloc();
                return false;
            } catch (const std::runtime_error&) {
                return false;
            }
        };
        const bool valid_a = valid_generation(a), valid_b = valid_generation(b);
        if (io_error) return false;
        // Probe for an unused generation by name only (no content read). Numbers
        // consumed by an earlier failed attempt in this session are skipped.
        uint32_t n = std::max({generation_, written_, a, b});
        bool available = false;
        for (unsigned attempt = 0; attempt < ProbeLimit && n < MaxGeneration; ++attempt) {
            ++n;
            Bytes probe;
            const auto result = files_.read(file_name(n), probe, 0);
            if (result == ReadResult::Error) return fail_io("Cannot inspect save generation");
            if (result == ReadResult::Missing) {
                available = true;
                break;
            }
        }
        written_ = n;
        if (!available) return fail("No free save generation; old files retained");
        const auto data = encode(workbook, view, n);
        if (!files_.write(file_name(n), data, true))
            return fail(files_.error() ? files_.error() : "Workbook write/close failed; prior save retained");
        Bytes verified;
        if (files_.read(file_name(n), verified, MaxFile) != ReadResult::Ok || verified != data)
            return fail_io("Save verification failed; prior save retained");
        Bytes head_bytes{'S', '4', '7', 'H'};
        u32(head_bytes, n);
        checksum(head_bytes);
        // Overwrite the head that does not name the newest valid prior save.
        const char* target = (n & 1) ? Head1 : Head0;
        if (valid_a && (!valid_b || a > b)) target = Head1;
        else if (valid_b) target = Head0;
        if (!files_.write(target, head_bytes, false))
            return fail(files_.error() ? files_.error() : "Save header failed; prior save retained");
        Bytes verified_head;
        if (files_.read(target, verified_head, 64) != ReadResult::Ok || verified_head != head_bytes)
            return fail_io("Save header verification failed");
        generation_ = n;
        error_[0] = 0;
        return true;
    } catch (const std::bad_alloc&) {
        return fail("Memory full during save; worksheet retained");
    } catch (const std::exception& e) {
        return fail(e.what());
    }
}

LoadResult Storage::load(Workbook& workbook, ViewState& view) {
    try {
        error_[0] = 0;
        // Reading needs no write access, so load does not call prepare().
        bool found = false, io_error = false;
        auto head = [&](const char* name) -> uint32_t {
            Bytes b;
            const auto result = files_.read(name, b, 64);
            if (result == ReadResult::Missing) return 0;
            found = true;
            if (result == ReadResult::Error) {
                io_error = true;
                fail_io("Cannot read a save header");
                return 0;
            }
            if (result != ReadResult::Ok || b.size() != HeadBytes || !checked(b, "S47H", HeadBytes)) return 0;
            const auto n = get32(b, 4);
            return n > 0 && n <= MaxGeneration ? n : 0;
        };
        std::array<uint32_t, 2> versions{head(Head0), head(Head1)};
        if (versions[0] < versions[1]) std::swap(versions[0], versions[1]);
        // An unreadable head may name a newer save, so opening the other one is a recovery.
        bool invalid = io_error;
        for (auto n : versions) {
            if (!n) continue;
            Bytes data;
            const auto read = files_.read(file_name(n), data, MaxFile);
            if (read != ReadResult::Ok) {
                invalid = true;
                if (read == ReadResult::Error) {
                    io_error = true;
                    fail_io("Cannot read a saved workbook");
                }
                continue;
            }
            try {
                ViewState candidate_view;
                std::vector<Record> records;
                parse(data, n, candidate_view, records);
                if (!workbook.replace(records)) {
                    fail(workbook.error());
                    if (workbook.memory_failure()) return LoadResult::Failed;
                    invalid = true;
                    continue;
                }
                view = candidate_view;
                generation_ = n;
                if (invalid) fail("Recovered previous valid save");
                else error_[0] = 0;
                return LoadResult::Loaded;
            } catch (const std::runtime_error&) {
                invalid = true;
            }
        }
        if (!found && !io_error) {
            error_[0] = 0;
            return LoadResult::Empty;
        }
        if (!error_[0]) fail("No valid save; current worksheet unchanged");
        return LoadResult::Failed;
    } catch (const std::bad_alloc&) {
        fail("Memory full during load; worksheet retained");
        return LoadResult::Failed;
    } catch (const std::exception& e) {
        fail(e.what());
        return LoadResult::Failed;
    }
}
}  // namespace sheets47
