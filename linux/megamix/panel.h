#pragma once

#include "media.h"
#include <array>
#include <atomic>
#include <cstring>
#include <mutex>

// USA Rev 1 RAW uses the same CI4 logo on both Titantrons. The arena view
// (mesh 057B, palette 081D) and stage view (0AA7, 0E32) have identical TMEM
// contents, including the palette. Match the complete RT64 v5 texture key,
// not the apron, truss art, entrance nameplate or smaller flanking displays.
namespace megamix::panel {
constexpr uint64_t rawLogo = 0xf0e93246a3d6fbbeULL;
constexpr unsigned density = 10;
constexpr unsigned side = 64 * density;
using Movie = std::shared_ptr<const media::Frame>;

// RT64 selects a texture while reading the display list, then uploads it on
// another thread. Assign each immutable picture its own cache entry before
// deduplication. Keep frames for pending uploads only, with a hard bound even
// if the renderer skips a submission. Never edit guest RAM or the stock key.
struct Entry {
    uint64_t key = 0;
    Movie movie;
};
inline std::array<Entry, 8> pending{};
inline std::weak_ptr<const media::Frame> latest;
inline std::atomic_uint64_t issued{0};
inline std::mutex guard;

inline uint64_t cacheKey(uint64_t original) {
    if (original != rawLogo) return original;
    auto movie = media::frame(media::Surface::Titantron);
    if (!movie) return original;
    std::lock_guard lock(guard);
    if (latest.lock() == movie) return rawLogo ^ issued.load();
    latest = movie;
    const uint64_t serial = ++issued;
    const uint64_t key = rawLogo ^ serial;
    pending[serial % pending.size()] = {key, std::move(movie)};
    return key;
}

// Pack lookups may use a legacy hash or file name based on the original
// TMEM, so exclude only keys issued above, even during a pack reload.
inline bool isMovie(uint64_t key) {
    const uint64_t serial = key ^ rawLogo;
    return serial != 0 && serial <= issued.load();
}

inline std::vector<uint8_t> render(uint64_t key) {
    if (!isMovie(key)) return {};
    Movie movie;
    {
        std::lock_guard lock(guard);
        auto& item = pending[(key ^ rawLogo) % pending.size()];
        if (item.key != key) return {};
        movie = std::move(item.movie);
    }
    if (!movie || movie->width != 1280 || movie->height != 720 ||
        movie->rgba.size() != 1280 * 720 * 4) return {};

    // The two meshes stretch their square UV domain across a 2:1 physical
    // screen (92x46 and 116x58). Fit the already aspect-correct 16:9 canvas
    // inside that surface, including opaque borders for narrower movies.
    constexpr unsigned width = (side * 8 / 9) & ~1u;
    constexpr unsigned left = (side - width) / 2;
    std::vector<uint8_t> pixels(side * side * 4);
    for (unsigned y = 0; y < side; ++y) {
        auto* dst = pixels.data() + 4 * y * side;
        const auto* src = movie->rgba.data() + 4 * ((2*y + 1) * 720 / (2*side)) * 1280;
        for (unsigned x = 0; x < left; ++x) {
            dst[4*x + 3] = 255;
            dst[4*(side-1-x) + 3] = 255;
        }
        for (unsigned x = 0; x < width; ++x)
            std::memcpy(dst + 4*(left+x), src + 4*((2*x+1)*1280 / (2*width)), 4);
    }
    return pixels;
}
} // namespace megamix::panel
