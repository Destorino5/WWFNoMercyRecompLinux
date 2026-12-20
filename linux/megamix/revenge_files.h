#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <vector>

// WCW/nWo Revenge (USA, NW2E). Readers use canonical cartridge byte order.
// File IDs start at 1. The next entry bounds the payload, including padding.
// See the VPW Studio file table notes and the game's loader at 0x80003684.
namespace megamix::revenge {
using Bytes = std::span<const uint8_t>;

inline uint16_t u16(Bytes bytes, size_t p) {
    if (p > bytes.size() || bytes.size() - p < 2) throw std::runtime_error("Truncated Revenge field");
    return (unsigned(bytes[p]) << 8) | bytes[p + 1];
}
inline uint32_t u32(Bytes bytes, size_t p) {
    return (uint32_t(u16(bytes, p)) << 16) | u16(bytes, p + 2);
}
inline std::vector<uint8_t> decompress(Bytes src) {
    const size_t size = u32(src, 0);
    if (!size || size > 0x400000) throw std::runtime_error("Invalid Revenge decompressed size");
    std::vector<uint8_t> dst;
    dst.reserve(size);
    std::array<uint8_t, 4096> dictionary{};
    size_t write = dictionary.size() - 18, pos = 4;
    auto take = [&]() {
        if (pos == src.size()) throw std::runtime_error("Truncated Revenge compressed file");
        return src[pos++];
    };
    auto put = [&](uint8_t v) {
        dictionary[write++ & 4095] = v;
        dst.push_back(v);
    };
    while (dst.size() < size) {
        const unsigned mask = take();
        for (unsigned flag = 1; flag <= 128 && dst.size() < size; flag <<= 1) {
            if (mask & flag) {
                put(take());
            } else {
                const unsigned low = take(), control = take();
                const unsigned where = low | ((control & 0xf0) << 4);
                const unsigned length = (control & 15) + 3;
                if (length > size - dst.size()) throw std::runtime_error("Bad Revenge run length");
                for (unsigned j = 0; j < length; ++j) put(dictionary[(where + j) & 4095]);
            }
        }
    }
    return dst;
}

inline std::vector<uint8_t> file(Bytes rom, unsigned id) {
    constexpr size_t table = 0xce2752, base = 0xdac50;
    constexpr unsigned entries = 30632 / 4;
    if (!id || id >= entries || rom.size() != 0x1000000 || u32(rom, 0x3b) != 0x4e573245)
        throw std::runtime_error("Expected a Revenge USA cartridge and valid file ID");
    const auto p = table + 4 * (id - 1);
    const auto start = u32(rom, p), end = u32(rom, p + 4) & ~1u;
    if ((start & ~1u) >= end || end > table - base)
        throw std::runtime_error("Bad Revenge file boundaries");
    const auto src = rom.subspan(base + (start & ~1u), end - (start & ~1u));
    if (!(start & 1)) return {src.begin(), src.end()};
    return decompress(src);
}
}
