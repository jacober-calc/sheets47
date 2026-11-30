// Original Sheets47 code, MIT license. Host paths stay under the supplied root.
#include "files.hpp"
#include <cstdio>
#include <fstream>

namespace sheets47 {
namespace {
bool plain_name(const std::string& name) {
    return name.find('/') == std::string::npos && name.find("..") == std::string::npos;
}
}  // namespace

bool HostFiles::prepare() {
    std::error_code ec;
    std::filesystem::create_directories(root_, ec);
    return !ec;
}

ReadResult HostFiles::read(const std::string& name, std::vector<uint8_t>& data, size_t max) {
    if (!plain_name(name)) return ReadResult::Error;
    std::error_code ec;
    const auto path = root_ / name;
    if (!std::filesystem::exists(path, ec)) return ec ? ReadResult::Error : ReadResult::Missing;
    const auto size = std::filesystem::file_size(path, ec);
    if (ec) return ReadResult::Error;
    if (size > max) return ReadResult::Invalid;
    std::ifstream file(path, std::ios::binary);
    if (!file) return ReadResult::Error;
    data.resize(size);
    file.read(reinterpret_cast<char*>(data.data()), std::streamsize(size));
    return file ? ReadResult::Ok : ReadResult::Error;
}

bool HostFiles::write(const std::string& name, const std::vector<uint8_t>& data, bool exclusive) {
    if (!plain_name(name)) return false;
    const auto path = (root_ / name).string();
    // "x" makes exclusive creation atomic (C11), like FatFs FA_CREATE_NEW.
    std::FILE* file = std::fopen(path.c_str(), exclusive ? "wbx" : "wb");
    if (!file) return false;
    const bool written = std::fwrite(data.data(), 1, data.size(), file) == data.size();
    const bool closed = std::fclose(file) == 0;
    return written && closed;
}
}  // namespace sheets47
