// Original Sheets47 code, MIT license.
#pragma once
#include "engine/workbook.hpp"
#include <cstddef>
#include <string>
#include <vector>

namespace sheets47 {
struct ViewState {
    Cell active{};
    uint16_t top = 0;
    uint8_t left = 0;
};

// Missing: no such file. Invalid: the file exists but is larger than allowed
// (its content cannot be a valid record). Error: the medium or firmware failed.
enum class ReadResult { Ok, Missing, Invalid, Error };

class FilePort {
public:
    virtual ~FilePort() = default;
    // Makes the data directory writable for a following write; reads do not need it.
    virtual bool prepare() = 0;
    virtual const char* error() const { return nullptr; }
    virtual ReadResult read(const std::string& name, std::vector<uint8_t>& data, size_t max_bytes) = 0;
    virtual bool write(const std::string& name, const std::vector<uint8_t>& data, bool create_new) = 0;
};

enum class LoadResult { Loaded, Empty, Failed };

class Storage {
public:
    explicit Storage(FilePort& files) : files_(files) {}
    bool save(const Workbook&, const ViewState&);
    LoadResult load(Workbook&, ViewState&);
    const char* error() const { return error_; }

private:
    FilePort& files_;
    uint32_t generation_ = 0;  // Newest generation this session loaded or saved.
    uint32_t written_ = 0;     // Newest generation number written, even by a failed save.
    char error_[96]{};
    bool fail(const char*);
    bool fail_io(const char*);
};

uint32_t crc32(const uint8_t*, size_t);
}  // namespace sheets47
