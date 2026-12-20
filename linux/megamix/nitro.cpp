// WCW Monday Nitro. The USA Rev 1 stage loader builds display lists, texture
// cache entries and the RT scene from a venue-specific pair of ID arrays.
// Give the extension its own arrays and cache keys. The game ROM, ordinary
// file table, RAW and save data remain unmodified.
#include "nitro.h"
#include "media.h"
#include "panel.h"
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
constexpr uint16_t ramp = 0x70e0, fascia = 0x70e2, ringside = 0x70e4;
constexpr uint16_t rail = 0x70e6, screen = 0x70e8;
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
    {ramp, vfile(0x315)}, {fascia, vfile(0x30b)}, {0x581, rail}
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

Blob convertModel(std::span<const uint8_t> rom, unsigned id, bool raise) {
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
    if (raise) {
        // Stage root is at z=1500. Put the portal at z=2490 and raise all
        // decorations by 160 units to meet No Mercy's walkable entrance.
        ++b[5];
        if (id != 0x314)
            for (unsigned j = 0; j < b[1]; ++j) b[8 + j * 8 + 2] -= 28;
    }
    return b;
}

// The donor's ramp is flat. Split its floor into panels that meet the US 1.1
// aisle and follow the guest's unchanged collision height, then widen the deck.
void fitFloor(Files& target) {
    auto& platform = file(target, vfile(0x314));
    if (platform.size() != 46) throw std::runtime_error("Unsupported Nitro floor");
    for (int v = 0; v < 4; ++v) {
        auto p = platform.data() + 8 + 8*v;
        p[0] = int8_t(p[0]) < 0 ? -83 : 83;
        p[2] = int8_t(p[2]) < 0 ? 1 : 60;
    }
    // Two vertices per station. Use the same UV direction as the donor mesh.
    Blob slope = {9,10,8,0,0,0,0,0};
    for (auto [z, y] : std::array<std::pair<int,int>, 5>{{{-97,0},{2,0}, {28,5}, {55,11}, {81,16}}}) {
        uint8_t shade = z < 0 ? 120 : 255;
        for (int x : {-11,11})
            slope.insert(slope.end(), {uint8_t(x), uint8_t(y), uint8_t(z),
                uint8_t(z<0 ? 0 : (81-z)*63/79), uint8_t(x<0 ? 31 : 0), shade,shade,shade});
    }
    for (uint8_t j : {0,2,4,6})
        for (int v : {j+2,j+3,j+1,j+1,j+0,j+2}) slope.push_back(v);
    file(target, ramp) = std::move(slope);
    Blob apron = {9,8,4,0,0,0,5,0};
    for (int side : {0,1}) {
        const int x = side ? 83 : -11;
        for (auto [u,v] : std::array<std::pair<int,int>,4>{{{0,31},{63,31},{63,0},{0,0}}})
            apron.insert(apron.end(), {uint8_t(u ? x-72 : x),uint8_t(v ? 0 : 16),1,
                uint8_t(u),uint8_t(v),185,185,185});
    }
    apron.insert(apron.end(), {0,1,2,2,3,0,4,5,6,6,7,4});
    file(target, fascia) = std::move(apron);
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

// The close-up pose uses a different local space, origin, aisle width and
// display list from the arena-wide shot. Reuse the imported set in that
// space too. The separately loaded foreground arch is not part of Nitro.
void fitEntrance(Files& target) {
    for (unsigned i=0; i<10; ++i) {
        auto& model = file(target,pose+i);
        model = file(target,stage[i].model);
        --model[5];
        model[6] -= 5;
        if (i == 2) {
            for (int j=0; j<4; ++j) {
                auto& z = model[10 + j*8];
                z = int8_t(z) == 1 ? -54 : 37;
            }
        } else if (i == 9) {
            model[5] = 1;
            for (int j=0; j<4; ++j) {
                auto p = model.data() + 8 + j*8;
                p[0] = int8_t(p[0]) < 0 ? -10 : 10;
                p[1] = int8_t(p[1]) < 0 ? -2 : 18;
            }
        } else {
            model[4] *= 2;
            for (unsigned j=0; j<model[1]; ++j) model[8 + 8*j] *= 2;
        }
    }
    auto& slope = file(target,pose+10);
    slope = file(target,vfile(0x314));
    slope[5] = slope[6] = 0;
    for (int j=0; j<4; ++j) {
        auto p = slope.data() + 8 + j*8;
        p[0] = int8_t(p[0]) < 0 ? -21 : 21;
        p[1] = int8_t(p[2]) == 1 ? -20 : 0;
        p[2] = int8_t(p[2]) == 1 ? -104 : -54;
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
    // The entrance screen needs a private cache key. Its animated version
    // must never replace a logo on stationary overhead signs.
    adapt(screen, 0x36b, 64, 64);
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

// The original logo is a square, 64 x 64 CI4 image. The display list loads
// exactly 2048 bytes into TMEM, plus a separate 16-colour palette. Staying
// inside those bounds preserves the stage's original occlusion and UVs.
using Colour = std::array<int,3>;
struct ScreenImage {
    std::array<uint8_t,2048> pixels{};
    std::array<uint8_t,32> palette{};
};
using Movie = std::shared_ptr<const megamix::media::Frame>;
Movie lastFrame;
uint32_t lastTexture;
ScreenImage encode(const megamix::media::Frame& frame) {
    constexpr int w = 64, h = 36, count = w*h;
    using Image = std::array<Colour,count>;
    Image samples{};
    for (int y=0; y<frame.height; ++y) {
        auto p = frame.rgba.data() + y * frame.width * 4;
        for (int x=0; x<frame.width; ++x, p+=4) {
            auto& c = samples[(y/10)*w+x/10];
            for (int k=0; k<3; ++k) c[k] += p[k];
        }
    }
    for (auto& colour : samples)
        for (int& v : colour) v = (v*31 + 12750) / 25500;

    // Median cut in the panel's native RGB555 colour space. Split on the
    // widest channel. Reserve entry zero for opaque black letterboxing.
    Image sorted = samples;
    std::array<Colour,16> colours{};
    auto quantize = [&](auto&& self, Image::iterator begin, Image::iterator end,
                        int start, int entries) -> void {
        if (entries == 1) {
            for (auto p = begin; p != end; ++p)
                for (int k=0; k<3; ++k) colours[start][k] += (*p)[k];
            int n = int(end - begin);
            for (auto& v : colours[start]) v = (v + n/2) / n;
            return;
        }
        int axis=0, span=-1;
        for (int k=0; k<3; ++k) {
            auto [lo,hi] = std::minmax_element(begin,end,
                [k](const auto& a,const auto& b){return a[k]<b[k];});
            if ((*hi)[k] - (*lo)[k] > span) {
                span = (*hi)[k] - (*lo)[k];
                axis = k;
            }
        }
        auto split = begin + (end - begin) * (entries / 2) / entries;
        std::nth_element(begin,split,end,
            [axis](const auto& a,const auto& b){return a[axis]<b[axis];});
        self(self, begin, split, start, entries/2);
        self(self, split, end, start + entries/2, entries - entries/2);
    };
    quantize(quantize, sorted.begin(), sorted.end(), 1, 15);
    ScreenImage image;
    for (int i=0; i<16; ++i) {
        auto [r,g,b] = colours[i];
        int value = (r<<11) | (g<<6) | (b<<1) | 1;
        image.palette[2*i] = value >> 8;
        image.palette[2*i+1] = value & 255;
    }
    for (int i=0; i<count; ++i) {
        int closest = 0, error = 3*32*32;
        for (int j=0; j<16; ++j) {
            int distance = 0;
            for (int k=0; k<3; ++k) {
                int d = samples[i][k] - colours[j][k];
                distance += d*d;
            }
            if (distance < error) {
                error = distance;
                closest = j;
            }
        }
        image.pixels[14*w/2 + i/2] |= closest << (i%2 ? 0 : 4);
    }
    return image;
}

// Revalidate the native cache and the stage object together before every
// upload. The guest frees and reuses these addresses between venues.
bool livePanel(uint8_t* ram, uint32_t texture, uint32_t palette) {
    if (!valid(texture,2056) || !valid(palette,32) ||
        ((texture | palette) & 7) || word(ram,texture) != 0x3f3f0010) return false;
    bool tex = false, pal = false;
    uint32_t node = word(ram,0x80047eb4);
    for (int i=0; node && i<1024; ++i, node=word(ram,node)) {
        if (!valid(node,12) || (node & 3)) return false;
        if (!half(ram,node+10)) continue;
        auto id = half(ram,node+8);
        auto ptr = word(ram,node+4);
        tex |= id == screen+1 && ptr == texture;
        pal |= id == screen && ptr == palette;
        if (tex && pal) return true;
    }
    return false;
}
} // namespace

namespace megamix {
bool initNitro(std::span<const uint8_t> rom) {
    ready = false;
    lastFrame.reset();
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
            putHalf(ram, base + 0x100 + 2*i, slot == 0 && parts[i].palette == logo ? screen : parts[i].palette);
        }
        return base;
    };
    if (half(ram,0x80083fde) == 0) {
        std::array<Part,73> closeup;
        closeup.fill({vfile(0x2f4),0});
        if (models == 0x800508a0 && palettes == 0x80050934 && count == 73) {
            for (unsigned i=0; i<11; ++i)
                closeup[i] = {uint16_t(pose+i), i == 9 ? screen : stage[i].palette};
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
extern "C" void nm_nitro_frame(uint8_t* ram) {
    if (!ready) return;
    Movie movie;
    if (megamix::isNitro())
        movie = megamix::media::frame();
    if (movie && (movie->fullscreen || movie->width != 640 || movie->height != 360 ||
                  movie->rgba.size() != 640*360*4)) movie.reset();
    if (!lastFrame && !movie) return;
    uint32_t texture = 0, palette = 0;
    for (auto [list, objects] : std::array<std::array<uint32_t,2>,2>{{
            {0x8007d88c,0x8007d890}, {0x8007b898,0x8007b8a0}}}) {
        if (!word(ram,list)) continue;
        auto panel = objects + 9*0x34;
        auto tex = word(ram,panel+0x20), pal = word(ram,panel+0x24);
        if (livePanel(ram,tex,pal)) {
            texture = tex;
            palette = pal;
            break;
        }
    }
    if (!texture) {
        megamix::panel::clear();
        lastFrame.reset();
        return;
    }
    if (movie == lastFrame && texture == lastTexture) return;
    if (movie) {
        const auto image = encode(*movie);
        megamix::panel::publish(image.pixels, image.palette, movie);
        copy(ram, texture+8, image.pixels);
        copy(ram, palette, image.palette);
    } else {
        megamix::panel::clear();
        copy(ram, texture, file(files,screen+1));
        copy(ram, palette, file(files,screen));
    }
    if (tracing && bool(lastFrame) != bool(movie))
        std::fprintf(stderr,"[Nitro] stage panel %s %08x\n",movie ? "playing" : "restored",texture);
    lastFrame = std::move(movie);
    lastTexture = texture;
}
