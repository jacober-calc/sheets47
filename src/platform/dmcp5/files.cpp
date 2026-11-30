// Original Sheets47 code, MIT license. No deletion or persistent write-enable.
#include "files.hpp"
#include "util/text.hpp"
#include "sdk.hpp"

namespace sheets47::dmcp5 {
namespace {
std::string path(const std::string& name) { return std::string(DataDirectory) + "/" + name; }

// Enables firmware disk writes for one operation and restores the caller's state.
class WriteAccess {
public:
    WriteAccess() : previous_(sys_is_disk_write_enable()) { sys_disk_write_enable(1); }
    ~WriteAccess() { sys_disk_write_enable(previous_); }
    WriteAccess(const WriteAccess&) = delete;
    WriteAccess& operator=(const WriteAccess&) = delete;
    bool enabled() const { return sys_is_disk_write_enable() != 0; }

private:
    int previous_;
};

// Owns an open FatFs handle; close() reports the flush result, and the
// destructor closes a handle still open when an exception unwinds.
class OpenFile {
public:
    explicit OpenFile(FIL& file) : file_(&file) {}
    ~OpenFile() {
        if (file_) f_close(file_);
    }
    OpenFile(const OpenFile&) = delete;
    OpenFile& operator=(const OpenFile&) = delete;
    FRESULT close() {
        auto* file = file_;
        file_ = nullptr;
        return f_close(file);
    }

private:
    FIL* file_;
};
}  // namespace

bool DeviceFiles::fail(const char* operation, int result) {
    TextWriter(error_).text(operation).text(" (code ").number(result).text("); worksheet retained");
    return false;
}

bool DeviceFiles::prepare() {
    error_[0] = 0;
    if (!sys_disk_ok()) return fail("Disk not ready", FR_NOT_READY);
    WriteAccess access;
    if (!access.enabled()) return fail("Disk write access refused", FR_WRITE_PROTECTED);
    const auto result = check_create_dir(DataDirectory);
    return result == 0 || fail("Cannot create /SHEETS47", result);
}

ReadResult DeviceFiles::read(const std::string& name, std::vector<uint8_t>& data, size_t max) {
    error_[0] = 0;
    if (!sys_disk_ok()) {
        fail("Disk not ready", FR_NOT_READY);
        return ReadResult::Error;
    }
    const auto filename = path(name);
    FIL file;
    const auto opened = f_open(&file, filename.c_str(), FA_READ);
    if (opened == FR_NO_FILE || opened == FR_NO_PATH) return ReadResult::Missing;
    if (opened != FR_OK) {
        fail("File open failed", opened);
        return ReadResult::Error;
    }
    OpenFile handle(file);
    const auto length = f_size(&file);
    if (length > max) {
        // An oversized file is content that cannot be valid, not a disk fault.
        const auto closed = handle.close();
        if (closed != FR_OK) {
            fail("File close failed", closed);
            return ReadResult::Error;
        }
        return ReadResult::Invalid;
    }
    data.resize(length);
    UINT count = 0;
    const auto read_result = f_read(&file, data.data(), UINT(data.size()), &count);
    const auto close_result = handle.close();
    if (read_result != FR_OK || close_result != FR_OK || count != data.size()) {
        fail("File read/close failed",
             read_result != FR_OK ? read_result : close_result != FR_OK ? close_result : FR_DISK_ERR);
        return ReadResult::Error;
    }
    return ReadResult::Ok;
}

bool DeviceFiles::write(const std::string& name, const std::vector<uint8_t>& data, bool create_new) {
    error_[0] = 0;
    if (!sys_disk_ok()) return fail("Disk not ready", FR_NOT_READY);
    const auto filename = path(name);
    WriteAccess access;
    if (!access.enabled()) return fail("Disk write access refused", FR_WRITE_PROTECTED);
    FIL file;
    const auto opened = f_open(&file, filename.c_str(), FA_WRITE | (create_new ? FA_CREATE_NEW : FA_CREATE_ALWAYS));
    if (opened != FR_OK) return fail("File write open failed", opened);
    OpenFile handle(file);
    UINT count = 0;
    const auto result = f_write(&file, data.data(), UINT(data.size()), &count);
    const auto closed = handle.close();  // Flush/close before restoring firmware protection.
    if (result != FR_OK || count != data.size() || closed != FR_OK)
        return fail("File write/close failed", result != FR_OK ? result : closed != FR_OK ? closed : FR_DISK_ERR);
    return true;
}
}  // namespace sheets47::dmcp5
