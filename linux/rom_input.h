#pragma once

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <vector>

#include "miniz.h"
#include "miniz_zip.h"

namespace nomercy {
inline std::string extension(const std::filesystem::path& path) {
    auto ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });
    return ext;
}

// Both Load ROM and --rom pass these bytes through librecomp's usual byte-order
// conversion and game hash check. Archive paths are never written to disk.
inline std::vector<uint8_t> read_rom(const std::filesystem::path& path) {
    constexpr size_t rom_size = 32u * 1024 * 1024;
    std::error_code ec;
    const auto size = std::filesystem::file_size(path, ec);
    if (ec || !size) return {};
    if (extension(path) != ".zip") {
        if (size != rom_size) return {};
        std::ifstream file(path, std::ios::binary);
        std::vector<uint8_t> bytes(rom_size);
        if (!file.read(reinterpret_cast<char*>(bytes.data()), bytes.size())) return {};
        return bytes;
    }

    mz_zip_archive archive{};
    if (!mz_zip_reader_init_file(&archive, path.c_str(), 0)) return {};
    std::unique_ptr<mz_zip_archive, decltype(&mz_zip_reader_end)> guard(&archive, mz_zip_reader_end);
    const mz_uint count = mz_zip_reader_get_num_files(&archive);
    mz_uint selected = count;
    for (mz_uint i = 0; i < count; ++i) {
        mz_zip_archive_file_stat stat{};
        if (!mz_zip_reader_file_stat(&archive, i, &stat)) return {};
        if (stat.m_is_directory || stat.m_uncomp_size != rom_size) continue;
        const auto ext = extension(stat.m_filename);
        if (ext != ".z64" && ext != ".v64" && ext != ".n64") continue;
        if (selected != count) return {};
        selected = i;
    }
    if (selected == count) return {};
    std::vector<uint8_t> bytes(rom_size);
    if (!mz_zip_reader_extract_to_mem(&archive, selected, bytes.data(), bytes.size(), 0)) return {};
    return bytes;
}
} // namespace nomercy
