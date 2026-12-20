#pragma once

#include "media.h"
#include <array>
#include <cstring>
#include <mutex>

// A stage frame traverses the game's display list before it reaches RT64.
// Match all 2048 index bytes and the palette, so a delayed upload uses the
// associated movie frame, never just the newest video image or a texture ID
// belonging to an object that has since been released.
namespace megamix::panel {
using Movie = std::shared_ptr<const media::Frame>;
struct Entry {
    std::array<uint8_t, 2048> indices;
    std::array<uint8_t, 32> colors;
    Movie movie;
};
inline std::array<Entry, 8> frames{};
inline unsigned cursor = 0;
inline std::mutex guard;

inline void publish(const std::array<uint8_t, 2048>& pixels,
                    const std::array<uint8_t, 32>& palette, const Movie& movie) {
    std::lock_guard lock(guard);
    Entry& item = frames[cursor++ % frames.size()];
    // N64 TMEM swaps the two 32-bit words in each odd-row 64-bit pair.
    for (unsigned i = 0; i < item.indices.size(); ++i)
        item.indices[i ^ ((i & 32) ? 4 : 0)] = pixels[i];
    item.colors = palette;
    item.movie = movie;
}

inline void clear() {
    std::lock_guard lock(guard);
    for (auto& f : frames) f.movie.reset();
}

inline Movie match(const uint8_t* tmem, unsigned bank) {
    if (bank > 15) return {};
    std::lock_guard lock(guard);
    const uint8_t* palette = tmem + 2048 + bank * 128;
    for (unsigned i = 0; i < frames.size(); ++i) {
        const auto& entry = frames[(cursor - 1 - i) % frames.size()];
        if (!entry.movie || std::memcmp(entry.indices.data(), tmem, entry.indices.size())) continue;
        unsigned j = 0;
        while (j < 16 && !std::memcmp(palette + j * 8, entry.colors.data() + j * 2, 2)) ++j;
        if (j == 16) return entry.movie;
    }
    return {};
}

inline std::vector<uint8_t> render(const uint8_t* tmem, unsigned bank) {
    const auto movie = match(tmem, bank);
    if (!movie || movie->fullscreen || movie->width != 640 || movie->height != 360 ||
        movie->rgba.size() != 640 * 360 * 4) return {};
    // Preserve both the 64x64 UV space and opaque bars around the 16:9 film.
    std::vector<uint8_t> pixels(640 * 640 * 4);
    for (unsigned y : {0u, 500u}) {
        for (unsigned i = y * 640; i < (y + 140) * 640; ++i) pixels[4 * i + 3] = 255;
    }
    std::memcpy(pixels.data() + 140 * 640 * 4, movie->rgba.data(), movie->rgba.size());
    return pixels;
}
}
