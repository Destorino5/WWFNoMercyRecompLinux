// WCW Monday Nitro. The USA Rev 1 stage loader builds display lists, texture
// cache entries and the RT scene from a venue-specific pair of ID arrays.
// Give the extension its own arrays and cache keys. The game ROM, ordinary
// file table, RAW and save data remain unmodified.
#include "nitro.h"
#include "registry.h"
#include "revenge_files.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
using Blob = std::vector<uint8_t>;
using Files = std::array<Blob, 256>;
constexpr uint32_t heap = 0x807a0000;
constexpr uint16_t first = 0x7000;
constexpr uint16_t vfile(unsigned revengeId) { return first + (revengeId - 0x2e0); }
constexpr uint16_t aisle = 0x70e0, wings = 0x70e2, ringside = 0x70e4;
constexpr uint16_t rail = 0x70e6;
constexpr uint16_t pose = 0x70a0;
constexpr uint16_t badge = 0x70c0;
constexpr uint16_t pad = 0x70f0, post = 0x70f2, postLink = 0x70f4;
constexpr uint16_t logo = vfile(0x36b);
Files files;
bool ready;
bool tracing;
std::array<uint8_t,4> rope{};

// N64Recomp stores bytes in little-endian 32-bit words on Linux.
bool valid(uint32_t p, size_t n) {
    return p >= 0x80000000u && p < 0x80800000u && n <= 0x80800000u - p;
}
uint32_t word(const uint8_t* ram, uint32_t p) {
    uint32_t v;
    std::memcpy(&v, ram + (p & 0x7fffffu), 4);
    return v;
}
uint16_t half(const uint8_t* ram, uint32_t p) {
    uint16_t v;
    std::memcpy(&v, ram + ((p & 0x7fffffu) ^ 2), 2);
    return v;
}
void putHalf(uint8_t* ram, uint32_t p, uint16_t v) {
    std::memcpy(ram + ((p & 0x7fffffu) ^ 2), &v, 2);
}
void putWord(uint8_t* ram, uint32_t p, uint32_t v) {
    std::memcpy(ram + (p & 0x7fffffu), &v, 4);
}
void copy(uint8_t* ram, uint32_t p, std::span<const uint8_t> b) {
    p &= 0x7fffffu;
    for (size_t i = 0; i < b.size(); ++i) ram[(p + i) ^ 3u] = b[i];
}

struct Part { uint16_t model, palette; };
constexpr Part stage[] = {
    {vfile(0x365), vfile(0x371)}, {vfile(0x366), vfile(0x371)},
    {vfile(0x314), vfile(0x315)}, {vfile(0x361), vfile(0x36d)},
    {vfile(0x362), vfile(0x36d)}, {vfile(0x363), vfile(0x36f)},
    {vfile(0x364), vfile(0x36f)}, {vfile(0x367), vfile(0x373)},
    {vfile(0x368), vfile(0x375)}, {vfile(0x360), logo},
    {aisle, vfile(0x315)}, {wings, vfile(0x315)}, {0x581, rail}
};
// The native skirts have two half panels per side. Revenge has one full panel.
// Keep all eight object slots for the native unload path, using Revenge's
// untextured zero-face placeholder for the four spare entries.
constexpr Part skirts[] = {
    {vfile(0x2f8), vfile(0x379)}, {vfile(0x2f4), 0},
    {vfile(0x2fb), vfile(0x379)}, {vfile(0x2f4), 0},
    {vfile(0x2f9), vfile(0x379)}, {vfile(0x2f4), 0},
    {vfile(0x2fa), vfile(0x379)}, {vfile(0x2f4), 0}
};
constexpr Part mat[] = {{vfile(0x2f6), vfile(0x377)}};
constexpr Part outside[] = {{ringside, vfile(0x369)}, {ringside+1, vfile(0x369)}};
constexpr Part lights[] = {
    {0x55e, 0x80b}, {0x55f, 0x80b}, {0x560, 0x80d},
    {0x55a, vfile(0x36b)}, {0x559, vfile(0x36b)}
};

Blob& file(Files& target, uint16_t id) { return target.at(id - first); }
uint8_t ci4(const Blob& tex, int x, int y) {
    const int p = y * (int(tex[0]) + 1) + x;
    return (tex.at(8 + p / 2) >> (p % 2 ? 0 : 4)) & 15;
}
void setCi4(Blob& tex, int x, int y, uint8_t value) {
    const int p = y * (int(tex[0]) + 1) + x;
    auto& byte = tex.at(8 + p / 2);
    byte = (p % 2) ? (byte & 0xf0) | value : (byte & 0xf) | (value << 4);
}
// Native UVs are fixed on the interactive posts, links and collision mats.
Blob resize(const Blob& tex, unsigned w, unsigned h) {
    Blob b(8 + w * h / 2, 0);
    b[0] = w - 1; b[1] = h - 1; b[3] = 16; b[4] = b[5] = 2;
    for (unsigned n = w; n > 1; n /= 2) ++b[6];
    for (unsigned n = h; n > 1; n /= 2) ++b[7];
    for (unsigned y = 0; y < h; ++y)
        for (unsigned x = 0; x < w; ++x)
            setCi4(b, x, y, ci4(tex, x * (tex[0]+1) / w, y * (tex[1]+1) / h));
    return b;
}

Blob convertModel(std::span<const uint8_t> rom, unsigned id, bool stagePart) {
    auto b = megamix::revenge::file(rom, id);
    if (b.size() < 8 || b[0] != 9 || b[1] > 32 || b[2] > 32 ||
        b.size() != size_t(8 + 8*b[1] + 3*b[2]))
        throw std::runtime_error("Unsupported Revenge arena mesh");
    for (size_t i = 8 + b[1]*8; i < b.size(); ++i)
        if (b[i] >= b[1]) throw std::runtime_error("Invalid Revenge triangle");
    // In No Mercy byte 7 contains a UV offset. Revenge used texture dimensions.
    b[7] = 0;
    // Grandstand scenery in Revenge has one uniform 0x49 vertex multiplier.
    // Map that neutral point to the modulated No Mercy display list.
    for (unsigned j = 0; j < b[1]; ++j)
        for (unsigned k = 5; k < 8; ++k) {
            auto& c = b[8 + j * 8 + k];
            c = std::min(255, c * 255 / 73);
        }
    // No Mercy positions the stage at z=1500. Move the scenery 280 units
    // closer to the ring, keeping the donor's original height and width.
    if (stagePart && id != 0x314)
        for (unsigned j = 0; j < b[1]; ++j) b[8 + j * 8 + 2] -= 28;
    return b;
}

// Tile the donor floor without stretching one texture across the entire
// aisle. The far edges of adjacent tiles share the same UVs. Coordinates
// here are in the mesh's signed ten-unit grid, relative to its origin.
void tile(Blob& mesh, const Blob& floor, int left, int right, int front, int rear,
          bool reverse = false, uint8_t shade = 255) {
    // AKI meshes store all vertices first, followed by the full index list.
    const unsigned base = mesh[1];
    for (int j = 0; j < 4; ++j) {
        auto p = floor.data() + 8 + j*8;
        mesh.insert(mesh.begin()+8+(base+j)*8, {uint8_t(int8_t(p[0]) < 0 ? left : right), 0,
            uint8_t(int8_t(p[2]) < 0 ? front : rear), uint8_t(reverse ? 63-p[3] : p[3]),
            p[4], shade, shade, shade});
    }
    for (unsigned j = 40; j < 46; ++j) mesh.push_back(base + floor[j]);
    mesh[1] += 4;
    mesh[2] += 2;
}

void fitFloor(Files& target) {
    auto& deck = file(target, vfile(0x314));
    if (deck.size() != 46 || deck[1] != 4 || deck[2] != 2 || deck[5] || deck[6] != 5)
        throw std::runtime_error("Unsupported Nitro floor");
    // World z=530 at ringside, z=2020 at the end of rail 581, z=2760
    // behind the towers. The aisle width matches the rails at x=+/-150.
    Blob path = {9,0,0,0,0,0,0,0};
    tile(path, deck, -15, 15, -97, -22);
    tile(path, deck, -15, 15, -22, 52, true);
    file(target, aisle) = std::move(path);
    Blob sides = {9,0,0,0,0,0,5,0};
    tile(sides, deck, -50, -15, -28, 46, false, 112);
    tile(sides, deck,  15,  50, -28, 46, false, 112);
    file(target, wings) = std::move(sides);
    Blob centre = {9,0,0,0,0,0,5,0};
    tile(centre, deck, -15, 15, -28, 46);
    deck = std::move(centre);
}

// Revenge rotates one quarter-floor model for each side. No Mercy uses two
// meshes (corners, straight sections) on the same transform. Bake rotations in
// pairs, matching the cut corners at +/-460 and the rails at +/-530.
void fitRingside(Files& target, const Blob& quarter) {
    if (quarter.size() != 46) throw std::runtime_error("Unsupported ringside mesh");
    for (int pair = 0; pair < 2; ++pair) {
        Blob model = {9,12,8,0,0,0,0,0};
        for (int side = 2*pair; side < 2*pair+2; ++side) {
            for (int v = 0; v < 6; ++v) {
                auto p = quarter.data() + 8 + 8*(v >= 4 ? v-2 : v);
                int x = (int8_t(p[0]) > 0 ? 1 : -1) * (v<2 ? 28 : (v<4 ? 46 : 50));
                int z = v<2 ? 28 : (v<4 ? 53 : 50);
                int u = std::clamp((int(p[3]) - 15) * 127 / 130, 0, 127);
                for (int j=0; j < side; ++j) {
                    int t = z;
                    z = -x;
                    x = t;
                }
                model.insert(model.end(), {uint8_t(x),0,uint8_t(z),uint8_t(u),p[4],255,255,255});
            }
        }
        for (int j : {0,6}) {
            for (size_t i = 40; i < 46; ++i) model.push_back(quarter[i] + j);
            for (int i : {1,4,2,0,3,5}) model.push_back(i + j);
        }
        file(target, ringside+pair) = std::move(model);
    }
}

// Keep the donor's proportions, including the square Nitro sign. The
// entrance overlay uses a different origin and no foreground arch or rails.
// Shift the whole set together by 800, putting the portal at local z=190.
constexpr unsigned poseParts = std::size(stage) - 1; // omit the arena guardrails
void fitEntrance(Files& target) {
    for (unsigned i = 0; i < poseParts; ++i) {
        auto& model = file(target, pose+i);
        model = file(target, stage[i].model);
        model[6] -= 5;
    }
}

void load(Files& target, std::span<const uint8_t> rom) {
    using namespace megamix::revenge;
    if (rom.size() != 0x1000000 || u32(rom, 0x10) != 0xdee596ab ||
        u32(rom, 0x14) != 0xaf3b7ae7 || rom[0x3f] != 0)
        throw std::runtime_error("Expected WCW/nWo Revenge USA NW2E");
    // Validate the NW2E Nitro venue definition, including its draw order.
    for (unsigned i = 0; i < 10; ++i) {
        const auto model = u16(rom, 0x374b6 + 2*i);
        const auto pal = u16(rom, 0x374f2 + 2*i);
        if (vfile(model) != stage[i].model || vfile(pal) != stage[i].palette)
            throw std::runtime_error("Unsupported Nitro set definition");
        file(target, stage[i].model) = convertModel(rom, model, true);
    }
    for (auto id : {0x2f4,0x2f6,0x2f8,0x2f9,0x2fa,0x2fb})
        file(target, vfile(id)) = convertModel(rom, id, false);
    for (auto pal : {0x2ee,0x2f1,0x30b,0x315,
                     0x325,0x327,0x329,0x32b,0x32d,0x32f,0x331,0x333,
                     0x369,0x36b,0x36d,0x36f,0x371,0x373,0x375,0x377,0x379}) {
        auto p = megamix::revenge::file(rom, pal);
        auto t = megamix::revenge::file(rom, pal+1);
        if (p.size() != 32 || t.size() < 8 || t[3] != 16 || t[6] > 7 || t[7] > 7 ||
            (1u<<t[6]) != unsigned(t[0]+1) || (1u<<t[7]) != unsigned(t[1]+1) ||
            t.size() != 8u + (t[0]+1)*(t[1]+1)/2)
            throw std::runtime_error("Unsupported Nitro CI4 image");
        t[4] = t[5] = 2; // No Mercy's texture-addressing flags.
        file(target, vfile(pal)) = std::move(p);
        file(target, vfile(pal+1)) = std::move(t);
    }
    fitFloor(target);
    fitEntrance(target);
    fitRingside(target, convertModel(rom, 0x2f5, false));
    auto adapt = [&](unsigned dest, unsigned source, unsigned w, unsigned h) {
        file(target, dest) = file(target, vfile(source));
        file(target, dest+1) = resize(file(target, vfile(source+1)), w, h);
    };
    adapt(post, 0x2ee, 32, 128);
    adapt(postLink, 0x2f1, 64, 64);
    adapt(pad, 0x379, 64, 32);
    adapt(rail, 0x30b, 128, 32);
    // No Mercy's nameplate accepts a 64 x 64 AKI TEX wrapper, with the
    // palette immediately preceding the 4-bit image.
    auto& brand = file(target,badge);
    brand = {'T','E','X',0, 0,64,0,64, 4,2,0,16, 0,0,0,0};
    auto& colours = file(target,logo);
    auto& pixels = file(target,logo+1);
    if (pixels.size() != 2056 || pixels[0] != 63 || pixels[1] != 63)
        throw std::runtime_error("Unexpected Nitro emblem dimensions");
    brand.insert(brand.end(),colours.begin(),colours.end());
    brand.insert(brand.end(),pixels.begin()+8,pixels.end());
    auto& label = file(target, pad+1);
    const auto& skirt = file(target, vfile(0x37a));
    for (unsigned y=0; y<32; ++y)
        for (unsigned x=0; x<64; ++x)
            setCi4(label, x,y,ci4(skirt,43+x*42/64,y));
    // NW2E 0x8000FC3C reads a four-byte intensity strip, once per colour.
    std::copy_n(rom.begin() + 0x37924, rope.size(), rope.begin());
}

} // namespace

namespace megamix {
bool initNitro(std::span<const uint8_t> rom) {
    ready = false;
    tracing = std::getenv("NM_NITRO_LOG") != nullptr;
    try {
        Files next;
        load(next,rom);
        files = std::move(next);
        ready = true;
        std::fprintf(stderr, "[Nitro] Installed Monday Nitro from NW2E into virtual file IDs 7000-70FF.\n");
    } catch (const std::exception& e) {
        std::fprintf(stderr,"[Nitro] %s\n",e.what());
    }
    return ready;
}
bool nitroReady() { return ready; }
}

extern "C" int nm_nitro_file(uint8_t* ram, uint32_t desc, uint32_t id, uint32_t dest) {
    if (!ready || !megamix::isNitro() || id < first || id >= first + files.size()) return 0;
    const auto& source = files[id-first];
    if (source.empty() || !valid(desc, 16) || (dest && !valid(dest, source.size()))) return 0;
    // These are already decoded. No PI DMA or ROM address is required.
    putWord(ram, desc, 0);
    putWord(ram, desc+4, uint32_t(source.size()));
    putWord(ram, desc+8, uint32_t(source.size()));
    putWord(ram, desc+12, 0);
    if (dest) copy(ram, dest, source);
    if (tracing && dest) std::fprintf(stderr,"[Nitro] file %04x -> %08x (%zu)\n",id,dest,source.size());
    return 1;
}

extern "C" uint32_t nm_nitro_list(uint8_t* ram, uint32_t models, uint32_t palettes, uint32_t count) {
    if (!ready || !megamix::isNitro()) return 0;
    if (tracing) std::fprintf(stderr,"[Nitro] list %08x %08x count %u\n",models,palettes,count);
    auto custom = [&](uint32_t slot, std::span<const Part> parts) -> uint32_t {
        if (count != parts.size() || count > 128 || slot >= 8) return 0;
        const auto base = heap + slot*0x200;
        for (unsigned i = 0; i < count; ++i) {
            putHalf(ram, base + 2*i, parts[i].model);
            putHalf(ram, base + 0x100 + 2*i, parts[i].palette);
        }
        return base;
    };
    if (half(ram,0x80083fde) == 0) {
        std::array<Part,73> closeup;
        closeup.fill({vfile(0x2f4),0});
        if (models == 0x800508a0 && palettes == 0x80050934 && count == 73) {
            for (unsigned i=0; i<poseParts; ++i)
                closeup[i] = {uint16_t(pose+i), stage[i].palette};
            return custom(6,closeup);
        }
        if ((models == 0x800509c8 && palettes == 0x800509e4 && count == 13) ||
            ((models == 0x80050a08 || models == 0x80050a0c) && count == 1))
            return custom(7,std::span(closeup).first(count));
    }
    if (half(ram,0x8007d798) != 0) return 0;
    if (models == 0x80050370 && palettes == 0x8005038c) return custom(0,stage);
    if (models == 0x80050040 && palettes == 0x80050048) return custom(1,mat);
    if (models == 0x800507b4) return custom(2,skirts);
    if (models == 0x80050780 && palettes == 0x800503a8) return custom(3,lights);
    if (models == 0x80050064 && palettes == 0x8005006c) return custom(4,outside);
    // Retain the collision-aligned crowd geometry, both animation frames and
    // painter's order, drawing the lower tiers with the Revenge spectators.
    for (auto [source, firstPalette, length] : std::array<std::array<uint32_t,3>,4>{{
            {0x800501bc,0x800501c4,3}, {0x800501dc,0x800501f0,9},
            {0x80050220,0x8005024c,22}, {0x800502ac,0x800502d8,22}}}) {
        if (models != source || count != length ||
            (palettes != firstPalette && palettes != firstPalette + count*2 + (count%2)*2)) continue;
        std::array<Part,22> people;
        for (unsigned i = 0; i < count; ++i) {
            auto pal = half(ram, palettes + 2*i);
            if (pal < 0x7b7 || pal > 0x7ed || !(pal & 1)) return 0;
            const bool back = pal >= 0x7c7 && pal <= 0x7cd;
            unsigned offset = pal - (back ? 0x7c7 : 0x7b7);
            // No Mercy orders A1 A2 B1 B2, Revenge A1 B1 A2 B2.
            unsigned donor = (back ? 0x32d : 0x325) + ((offset&4)>>1) + ((offset&2)<<1);
            people[i] = {half(ram, models + 2*i), vfile(donor)};
        }
        return custom(5, std::span(people).first(count));
    }
    return 0;
}

extern "C" uint32_t nm_nitro_material(uint8_t* ram, uint32_t texture, uint32_t palette) {
    if (!ready || !megamix::isNitro() || half(ram,0x8007d798) != 0 || texture != palette + 1) return 0;
    if (tracing && palette >= 0x7b0 && palette < 0x940)
        std::fprintf(stderr,"[Nitro] material %04x\n",palette);
    switch (palette) {
        case 0x7f7: return post;
        case 0x7f9: return pad;
        case 0x7fb: return postLink;
        case 0x7fd: return rail;
        default: return 0;
    }
}
extern "C" void nm_nitro_ropes(uint8_t* ram, uint32_t vertices, uint32_t side) {
    // The native dynamics pass updates each side's 7 sections x 3 ropes x
    // 4 vertices in place. Only colour the live venue's own vertex buffer.
    constexpr unsigned count = 7 * 3 * 4;
    if (!ready || !megamix::isNitro() || half(ram,0x8007d798) != 0 ||
        side >= 4 || !valid(vertices, count*16) || (vertices & 7) ||
        word(ram,0x8008400c + side*0xdc) != vertices) return;
    if (word(ram,vertices+12) == (rope[0] * 0x01010100u | 255)) return;
    for (unsigned i = 0; i < count; ++i)
        putWord(ram, vertices + 16*i + 12, rope[i%4] * 0x01010100u | 255);
}
extern "C" uint32_t nm_nitro_badge(uint8_t* ram, uint32_t row, uint32_t original) {
    // Only redirect the single event logo draw. Native texture references,
    // dynamic plate layout and the original artwork stay owned by the HUD.
    if (!ready || !megamix::isNitro() || row != 0x801252b6 || half(ram,row) != 0x4673)
        return original;
    constexpr uint32_t address = heap + 0x1000;
    copy(ram,address,file(files,badge));
    return address;
}
extern "C" uint32_t nm_nitro_lighting(const uint8_t* ram, uint32_t profile) {
    // The template contributes a blue pulse (0x0100). Use No Mercy's
    // neutral preset at the entrance lighting lookup only. The original
    // transition and fade logic still owns the three light channels.
    if (!ready || !megamix::isNitro()) return profile;
    const auto player = word(ram,0x80133b94);
    return player < 4 && megamix::isDdp(player) ? profile & ~0xf00u : profile;
}
extern "C" uint32_t nm_nitro_emitter_height(uint32_t row, uint32_t y) {
    // The first five RAW group-20 emitters are on the raised deck at
    // z=2350. Their effects remain stock, but the deck is at y=0 on Nitro.
    constexpr uint32_t start = 0x80131dac;
    if (!ready || !megamix::isNitro() || row-start >= 5*8 || (row-start)%8 || y != 160)
        return y;
    return 0;
}
