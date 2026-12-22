#pragma once

#include "media.h"
#include <array>
#include <atomic>
#include <cstring>
#include <mutex>

#include <algorithm>
#include <cmath>

// Match the complete CI4/TLUT key of each physical display on US Rev 1.
// Far and close meshes are separate. Some logos animate through several
// palettes and SmackDown's oval consists of two adjacent texture pages.
namespace megamix::panel {
constexpr uint64_t rawLogo = 0xf0e93246a3d6fbbeULL;
constexpr unsigned density = 10;
constexpr unsigned side = 64 * density;
using Movie = std::shared_ptr<const media::Frame>;
enum class Surface { Main, Left, Right, OvalLeft, OvalRight, Narrow, Octagon, ArchLeft, ArchRight, Wall, Top, Bottom };
struct Tile {
    uint64_t hash;
    Surface surface;
    unsigned w=64, h=64;
};
inline constexpr Tile tiles[] = {
    {0x1cfe6872d1cfb901ULL, Surface::Wall}, // Bash hut, opaque screen
    {0x42814bb381011c2aULL, Surface::Wall}, // Starrcade, four UV quadrants
    {0xd8ac42775b894a11ULL, Surface::Main}, // NW2E 0358/0359, both Souled Out distances
    {0xf0e93246a3d6fbbeULL, Surface::Main}, // 081E
    {0xe7a7267beb0c1478ULL, Surface::Main}, // 0838
    {0xe8287aacaf7465b0ULL, Surface::Main}, // 0E75
    {0x55eaa30b53e0f8c3ULL, Surface::OvalLeft}, // 0850
    {0x0e65f6a540663b8fULL, Surface::OvalRight}, // 0852
    {0x250b63d8cd31978cULL, Surface::OvalLeft}, // 0EAF
    {0xb914029b611d4dc4ULL, Surface::OvalRight}, // 0EB1
    {0x6459775a73876d4eULL, Surface::Left}, // 0874
    {0xdeeb023d84773714ULL, Surface::Right}, // 0876
    {0xde6b1d49820dbeacULL, Surface::Main}, // 0EF7
    {0x2d3b98b713b30196ULL, Surface::Narrow, 128, 32}, // 0F1F
    {0x1f04c58980380971ULL, Surface::ArchLeft}, // 087C
    {0xd350164007e99c4eULL, Surface::ArchRight}, // 0886
    {0x9021fda859015d20ULL, Surface::Top}, // 713B
    {0xca4979c5f092fb2dULL, Surface::Bottom}, // 713D
    {0x131f6757e4af5850ULL, Surface::Octagon}, // 0F57
    {0xccd7399bd80b1031ULL, Surface::Octagon}, // 0F59
    {0xe5c6c88ec41226d8ULL, Surface::Octagon}, // 0F5B
    {0xef5f5017ba000f0cULL, Surface::Octagon}, // 0F5D
    {0x2380ef449cf32582ULL, Surface::Octagon}, // 0F5F
    {0x4d36adca3787e212ULL, Surface::Octagon}, // 0F61
    {0x305cc5db5b15512dULL, Surface::Octagon}, // 0F63
    {0xd1ad6b93d419a0e8ULL, Surface::Octagon}, // 0F65
    {0x95aa1c2c6a26fd3cULL, Surface::Octagon}, // 0F67
    {0xde1b4a65bf3cab0fULL, Surface::Octagon}, // 0F69
    {0x018cfaedad5bf7d0ULL, Surface::Octagon}, // 0F6B
    {0x09f193e81ff0fc7fULL, Surface::Main}, // 08CA
    {0x6edd613a9a6ec47aULL, Surface::Main}, // 0FED
};
inline const Tile* lookup(uint64_t hash) {
    static constexpr auto buckets = [] {
        std::array<const Tile*,128> rows{};
        for (auto& tile:tiles) {
            unsigned i=tile.hash%rows.size();
            while (rows[i]) i=(i+1)%rows.size();
            rows[i]=&tile;
        }
        return rows;
    }();
    for (unsigned i=hash%buckets.size(); buckets[i]; i=(i+1)%buckets.size())
        if (buckets[i]->hash==hash) return buckets[i];
    return nullptr;
}

// Keep pending uploads bounded and give both halves of the same frame
// independent cache keys. The animation pages of a display reuse one key.
struct Entry {
    uint64_t key = 0;
    Movie movie;
    Tile tile{};
};
struct Last {
    std::weak_ptr<const media::Frame> movie;
    uint64_t key = 0;
};
inline std::array<Entry, 16> pending{};
inline std::array<Last, size_t(Surface::Bottom)+1> latest{};
inline std::atomic_uint64_t issued{0};
inline std::mutex guard;

inline uint64_t cacheKey(uint64_t original) {
    const Tile* tile = lookup(original);
    if (!tile) return original;
    auto movie = media::frame(media::Surface::Titantron);
    if (!movie) return original;
    std::lock_guard lock(guard);
    auto& last = latest[size_t(tile->surface)];
    if (last.movie.lock()==movie) return last.key;
    const uint64_t serial = ++issued;
    const uint64_t key = rawLogo ^ serial;
    last = {movie,key};
    pending[serial % pending.size()] = {key, std::move(movie), *tile};
    return key;
}
inline bool isMovie(uint64_t key) {
    const uint64_t serial = key ^ rawLogo;
    return serial != 0 && serial <= issued.load();
}

inline std::vector<uint8_t> render(uint64_t key,const std::vector<uint8_t>& tmem={}) {
    if (!isMovie(key)) return {};
    Entry entry;
    {
        std::lock_guard lock(guard);
        auto& item = pending[(key ^ rawLogo) % pending.size()];
        if (item.key != key) return {};
        entry = std::move(item);
    }
    const auto& movie=entry.movie;
    if (!movie) return {};
    const int w=movie->width, h=movie->height;
    const bool native=w==64 && h==64;
    if ((!native && (w!=1280 || h!=720)) || movie->rgba.size()!=size_t(w*h*4)) return {};
    const unsigned width=entry.tile.w*density, height=entry.tile.h*density;
    std::vector<uint8_t> pixels(width*height*4);
    const Surface part = entry.tile.surface;
    // SummerSlam's distant, eight-texel-high marquee shares the
    // same two pages as the arch. Keep its truss and alpha intact.
    const bool arch = part==Surface::ArchLeft || part==Surface::ArchRight;
    if (arch && tmem.size()!=4096) return {};
    const bool oval = part==Surface::OvalLeft || part==Surface::OvalRight;
    const bool first = part==Surface::Left || part==Surface::OvalLeft;
    const bool pair = first || part==Surface::Right || part==Surface::OvalRight;
    const bool split = part==Surface::Top || part==Surface::Bottom;
    const bool crop = part==Surface::Octagon || split;
    const unsigned fit = native ? width : (width*8/9) & ~1u;
    const unsigned left = (width-fit)/2;
    for (unsigned y=0; y<height; ++y) {
        const float v = float(y+0.5f)/height;
        const float py = split ? (v + (part==Surface::Bottom))*0.5f : v;
        const int sy = std::clamp(int(h*(arch ? 0.5f+(v*8.f-0.5f)*.43f : part==Surface::Narrow ? 0.5f+(v-0.5f)*0.6f : py)),0,h-1);
        const auto* src = movie->rgba.data()+4*w*sy;
        for (unsigned x=0; x<width; ++x) {
            auto* dst=pixels.data()+4*(y*width+x);
            const float u = float(x+0.5f)/width;
            float px = pair ? (u + !first)*0.5f : u;
            if (arch) {
                const unsigned col=x/density, row=y/density;
                const float local=64*u-(part==Surface::ArchLeft ? 34.f : -30.f);
                if (row>=8 || local<0 || local>=52) {
                    const auto byte=tmem[(row*32+col/2)^((row&1)*4)];
                    const auto index=(col&1)?(byte&15):(byte>>4);
                    const auto* c=tmem.data()+2048+8*index;
                    const unsigned rgba=(c[0]<<8)|c[1];
                    for (int j=0;j<3;++j) dst[j]=((rgba>>(11-5*j))&31)*255/31;
                    dst[3]=(rgba&1)?255:0;
                    continue;
                }
                px=local/52;
            }
            float dx=std::abs(2*px-1), dy=std::abs(2*py-1);
            if (oval && dx*dx+dy*dy>0.98f) continue;
            if (crop && (std::max(dx,dy)>0.97f || dx+dy>1.375f)) continue;
            if (part==Surface::Main && (x<left || x>=left+fit)) { dst[3]=255; continue; }
            const int sx = part==Surface::Main ? int((2*(x-left)+1)*w/(2*fit))
                         : int(w*(crop ? 0.5f+(px-0.5f)*(native ? .82f : .625f) : px));
            std::memcpy(dst, src+4*std::clamp(sx,0,w-1),4);
        }
    }
    return pixels;
}
} // namespace megamix::panel
