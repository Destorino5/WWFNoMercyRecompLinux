// Runtime import of WCW wrestlers from the player's canonical NW2E image. No guest ROM,
// wrestler table, CAW, save, or built-in animation slot is used as storage.
#include "megamix/revenge.h"
#include "megamix/cutter.h"
#include "megamix/entrance_frame.h"
#include "megamix/revenge_files.h"
#include "megamix/stage_movie.h"
#include "megamix/revenge_moves.h"
#include "megamix/registry.h"
#include "page_moves.h"
#include "native60_timing.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <climits>
#include <memory>
#include <unordered_map>

extern "C" void wcw_interp_retain_joint(uint32_t address, unsigned reads);

namespace megamix {
namespace {
using namespace revenge;
using Data = std::vector<uint8_t>;
// Reserved Expansion Pak pages 0x76–0x79 and 0x7b. The arena owns page 0x7a.
constexpr unsigned base = 0x790000;
constexpr unsigned vertexBase = 0x7b0000;
constexpr unsigned vertexLast = base - 3*0x10000 + 0x8400;
constexpr unsigned vertexStride = 0x2900; // one copy of the active pose
static_assert(vertexBase + 6 * vertexStride <= vertexBase + 0x10000);
constexpr unsigned scripts = base + 0xd000;
constexpr unsigned scriptStride = 0x600; // per slot, alternating task parity
static_assert(vertexLast + 2 * vertexStride <= base - 2*0x10000);
static_assert(scripts + scriptStride * 8 == base + 0x10000);

struct Part {
    unsigned vertices{}, material{}, count{}, high{}, low{};
    unsigned texWord{}, paletteWord{};
};
struct Outfit {
    // RDRAM word order. Only derived geometry and texture data live here.
    std::vector<uint32_t> gfx, vertices;
    std::array<Part, 21> parts{};
    // Each group includes UV duplicates in both adjoining materials.
    std::vector<std::vector<unsigned>> torsoRings;
    unsigned page{};
    unsigned cursor() const { return page + unsigned(gfx.size()) * 4; }
    void pair(uint32_t a, uint32_t b) { gfx.push_back(a); gfx.push_back(b); }
    unsigned copy(Bytes data) {
        if (data.size() % 8) throw std::runtime_error("Misaligned DDP texture");
        const unsigned addr = cursor();
        for (size_t i = 0; i < data.size(); i += 4) gfx.push_back(u32(data, i));
        return addr;
    }
};
struct Fighter {
    std::array<Outfit,4> outfits;
    Data parameters, damage, moves;
    std::array<const Binding*, 548> actions{};
    std::array<unsigned,548> master{};
    std::array<uint16_t,548> redirects{};
    bool nativeRearCorner=false;
    cutter::Pair cutter;
    std::unordered_map<unsigned, Data> motions;
};
using Page = std::array<std::unique_ptr<Fighter>,std::size(roster::imports)>;
Page fighters;
auto& ddp= fighters[0];

unsigned pointer(Bytes rom, unsigned table, unsigned index) {
    const auto p = u32(rom, table + 4 * index);
    if (p < 0x80000400 || p >= 0x80040000 || p % 4) throw std::runtime_error("Invalid DDP table");
    return p - 0x80000000u + 0xc00;
}

// Revenge 0x8000B884 resolves red palette entries using the wrestler's skin
// index and a part-specific ramp. Equipment also has a second (mask)
// palette. Pure green and blue in the mask select independent dye ramps
// from 0A51. Index 15 retains the unmodified colour of that texel.
void dye(Bytes colors, unsigned green, unsigned blue, Data& palette) {
    if (palette.size() < 64) return;
    for (unsigned i=0;i<32;i+=2) {
        const auto mask = u16(palette,32+i);
        if (mask < 2) continue;
        const bool primary = !(mask & ~0x07c1);
        if (!primary && (mask & ~0x003f)) continue;
        const unsigned tone = primary ? green : blue;
        if (tone >= 15) continue;
        unsigned level = (mask >> (primary ? 7 : 2)) & 15;
        const auto c = u16(colors,32*tone + 2*(15-level));
        palette[i] = uint8_t(c >> 8);
        palette[i+1] = uint8_t(c);
    }
}

void skin(Bytes rom, unsigned part, unsigned shade, Data& palette) {
    const unsigned ramp = u16(rom, 0x3146c + part * 2);
    if (!ramp || part == 4 || part == 5 || part == 20) return;
    auto values = file(rom, ramp);
    for (unsigned i = 0; i < 32; i += 2) {
        unsigned entry = u16(palette, i);
        if (entry > 1 && (entry & 0x7fe) == 0) {
            unsigned color = u16(values, 32 * shade + (entry >> 12) * 2);
            palette[i] = uint8_t(color >> 8);
            palette[i + 1] = uint8_t(color);
        }
    }
}

// Each mesh has two optional runs of vertices welded to adjacent bones.
// High and low nibbles correspond to the last and penultimate parameters
// of Revenge's 0x80005014. Both solvers use joints 1..19. Mesh 20
// (hair) is a head attachment, not an independently animated joint.
constexpr std::array<std::array<unsigned, 2>, 21> joints{{
    {}, {14,7}, {3,1}, {}, {5,3}, {}, {}, {1,6}, {}, {}, {},
    {12,9}, {}, {}, {1,13}, {}, {19,17}, {}, {}, {}, {}
}};
constexpr unsigned chest = 3, neck = 4, headJoint = 5, hair = 20;

// The shirt is one surface split across two texture pages. Its duplicated
// border vertices have different normals. Share the average across both
// pages, counting each side once even if a UV wraps. The front also
// needs continuous texture coordinates across the printed diamond.
void weldShirt(Outfit& out, bool diamond) {
    const auto& shirt = out.parts[2];
    const auto& upper = out.parts[chest];
    // Type 2 stores two slightly different encodings of the same band.
    // Filtering can still pick up that difference even at a welded edge.
    // Use the chest's ten rows and its CI4 colour table on both sides.
    constexpr unsigned overlap = 10, stride = 128 / 2 / 4; // words per row
    constexpr unsigned rowOffset = (32 - overlap) * 32; // S10.5
    if (diamond) {
        if (upper.paletteWord - upper.texWord != 32 * stride ||
            shirt.paletteWord - shirt.texWord != 32 * stride)
            throw std::runtime_error("Unexpected DDP diamond shirt pages");
        std::copy_n(out.gfx.begin() + upper.paletteWord - overlap * stride,
                    overlap * stride, out.gfx.begin() + shirt.texWord);
        std::copy_n(out.gfx.begin() + upper.paletteWord, 8, out.gfx.begin() + shirt.paletteWord);
    }
    auto vertex = [&](const Part& part, unsigned i) { return &out.vertices[part.vertices / 4 + 4*i]; };
    auto coincides = [](const uint32_t* a, const uint32_t* b) {
        return a[0] == b[0] && a[1] == b[1];
    };
    for (unsigned i = 0; i < shirt.high; ++i) {
        auto* a = vertex(shirt, i);
        unsigned j = 0;
        while (j < i && !coincides(a, vertex(shirt, j))) ++j;
        if (j < i) continue;
        unsigned k = 0;
        while (k < upper.count && !coincides(a, vertex(upper, k))) ++k;
        if (k == upper.count) throw std::runtime_error("Unmatched DDP shirt seam");
        const auto* b = vertex(upper, k);
        // Keep the chest coordinates across the logo. On the back the
        // lower page starts exactly at the wrap, so move the upper T
        // instead. Preserve both S copies where the shirt wraps around.
        const bool front = int16_t(a[1] >> 16) > 0;
        if (diamond && front && uint16_t(b[2]) < rowOffset)
            throw std::runtime_error("Bad DDP shirt UV");
        uint32_t normal = 0xff;
        for (unsigned shift : {8u, 16u, 24u}) {
            int sum = int8_t(a[3] >> shift) + int8_t(b[3] >> shift);
            normal |= uint32_t(uint8_t(sum / 2)) << shift;
        }
        auto& group=out.torsoRings.emplace_back();
        auto assign = [&](const Part& part, unsigned limit) {
            for (unsigned n = 0; n < limit; ++n) {
                auto* v = vertex(part, n);
                if (!coincides(a, v)) continue;
                group.push_back(part.vertices+16*n);
                v[3] = normal;
                if (!diamond) continue;
                if (&part == &shirt) {
                    if (front) v[2] = b[2] - rowOffset;
                    else if (std::abs(int(v[2] >> 16) - int(b[2] >> 16)) <= 32)
                        v[2] = (b[2] & 0xffff0000) | uint16_t(v[2]);
                } else if (!front) {
                    v[2] = (v[2] & 0xffff0000) | (uint16_t(a[2]) + rowOffset);
                }
            }
        };
        assign(shirt, shirt.high);
        assign(upper, upper.count);
    }
    if (out.torsoRings.size()!=8) throw std::runtime_error("Unexpected DDP torso topology");
}

void encode(Outfit& out, Part& dst, Bytes model, Bytes tex, Bytes pal, bool closeCollar=false) {
    if (model.size() < 8 || tex.size() < 8 || pal.size() < 32) throw std::runtime_error("Missing DDP part");
    const unsigned count = model[1] & 127, faces = model[2];
    const unsigned hi = model[3] >> 4, lo = model[3] & 15;
    const unsigned width = tex[0] + 1, height = tex[1] + 1;
    const bool ci8 = u16(tex, 2) == 256;
    const auto payload = tex.subspan(8);
    if (model[0] != 0 || !count || count > 64 || hi + lo > count || !faces ||
        model.size() < 8 + 8 * count + 3 * faces || pal.size() < (ci8 ? 512 : 32) ||
        width < 16 || payload.size() > 2048 || payload.size() != width * height / (ci8 ? 1 : 2) ||
        tex[6] > 7 || tex[7] > 7 || (1u << tex[6]) != width || (1u << tex[7]) != height)
        throw std::runtime_error("Bad DDP model/texture dimensions");

    const auto texture = out.copy(payload);
    const auto palette = out.copy(pal.first(ci8 ? 512 : 32));
    dst = {unsigned(out.vertices.size()) * 4, 0, count, hi, lo,
           (texture - out.page) / 4, (palette - out.page) / 4};

    // Revenge 0x8000486C. The origin is in sixteens, UVs in texels.
    for (unsigned i = 0; i < count; ++i) {
        const auto v = model.subspan(8 + 8 * i, 8);
        auto xyz = [&](unsigned k) -> uint32_t {
            return uint16_t(int8_t(v[k]) + 16 * int8_t(model[4 + k]));
        };
        unsigned s = 32 * (v[3] + (model[7] & 240)) + 8;
        unsigned t = 32 * (v[4] + ((model[7] & 15) * 16)) + 8;
        out.vertices.insert(out.vertices.end(), {
            (xyz(0) << 16) | xyz(1), xyz(2) << 16,
            (s << 16) | t, (u32(v, 4) << 8) | 0xffu});
    }

    // Use the native F3DEX2 part material and indexed texture path so the
    // imported mesh participates in the same lighting and arena occlusion.
    dst.material = out.cursor();
    out.pair(0xd7000002, 0xffffffff);
    out.pair(0xe200001c, 0x0f0a7008);
    out.pair(0xfc15fe2b, 0xfffff3f9);
    out.pair(0xe3000a01, 0);
    out.pair(0xe3001001, 0x8000);
    out.pair(0xfd100000, palette);
    out.pair(0xe8000000, 0);
    out.pair(0xf5000100, 0x07000000);
    out.pair(0xe6000000, 0);
    out.pair(0xf0000000, ci8 ? 0x073fc000 : 0x0703c000);
    out.pair(0xe7000000, 0);
    out.pair(0xfd500000, texture);
    const unsigned tile = ((tex[5] & 1u) << 18) | (tex[7] << 14) | ((tex[4] & 1u) << 8) | (tex[6] << 4);
    out.pair(0xf5500000, 0x07000000 | tile);
    out.pair(0xe6000000, 0);
    const unsigned line = width / (ci8 ? 8 : 16);
    out.pair(0xf3000000, 0x07000000 | ((unsigned(payload.size()) / 2 - 1) << 12) | (2048 / line));
    out.pair(0xe7000000, 0);
    out.pair((ci8 ? 0xf5480000 : 0xf5400000) | (line << 9), tile);
    out.pair(0xf2000000, ((width - 1) << 14) | ((height - 1) << 2));
    out.pair(0xd9fff9ff, 0);
    out.pair(0xd9ffffff, 0x400);
    if (closeCollar) {
        // NW2E 0B11. The front of this short collar can fold below the
        // shoulder rim. No Mercy uses painter order, so two-sided triangles
        // expose the dark inside of the throat through the back of the neck.
        // Close the shoulder opening first, then paint the outward strip.
        // These eight duplicates share the chest load and its seam normals.
        if (count!=19 || hi!=10 || lo!=9 || width!=64 || height!=32)
            throw std::runtime_error("Unexpected Bulldog collar topology");
        constexpr unsigned rim[]{10,13,12,15,17,16,14,11};
        for (unsigned i:rim) {
            const auto* v=&out.vertices[dst.vertices/4+4*i];
            const uint32_t uv=((44*32+8)<<16)|(30*32+8);
            const std::array<uint32_t,4> vertex{v[0],v[1],uv,v[3]};
            out.vertices.insert(out.vertices.end(),vertex.begin(),vertex.end());
        }
        dst.low+=std::size(rim);
        dst.count+=std::size(rim);
        auto fan=[&](unsigned i) {
            return (count<<17) | ((count+i)<<9) | ((count+i+1)<<1);
        };
        for (unsigned i=1;i<7;i+=2) out.pair(0x06000000|fan(i),fan(i+1));
    }
    const auto triangles = model.subspan(8 + count * 8, faces * 3);
    auto triangle = [&](unsigned i) {
        const auto tri = triangles.subspan(i * 3, 3);
        if (std::max({tri[0], tri[1], tri[2]}) >= count) throw std::runtime_error("Invalid DDP triangle");
        return (tri[0] << 17) | (tri[1] << 9) | (tri[2] << 1);
    };
    for (unsigned i = 0; i < faces; i += 2) {
        if (i + 1 == faces) out.pair(0x05000000 | triangle(i), 0);
        else out.pair(0x06000000 | triangle(i), triangle(i + 1));
    }
    out.pair(0xe7000000, 0);
    out.pair(0xdf000000, 0);
}

// Match duplicate border vertices by bind position AND owning joint. The
// imported skin is split into textured pieces. In NW2E the chest normal at
// the throat points up, while the very same point on the neck faces forward.
// A hard lighting step there looks like a block under the jaw at select zoom.
void bindSeams(Outfit& out) {
    auto at=[&](unsigned i,unsigned j){return out.vertices.data()+out.parts[i].vertices/4+4*j;};
    for (unsigned part:{1u,4u,7u,11u,14u,16u}) {
        const auto& dst=out.parts[part];
        for (unsigned j=0;j<dst.high+dst.low;j++) {
            const auto owner=joints[part][j>=dst.high];
            // Retain the sharp underside of the chin and the hairline.
            if (owner==headJoint) continue;
            auto* v=at(part,j);
            const auto& src=out.parts[owner];
            for (unsigned k=src.high+src.low;k<src.count;k++) {
                auto* n=at(owner,k);
                if (v[0]!=n[0] || v[1]!=n[1]) continue;
                // The rigid piece owns the lighting. UVs, palette and
                // optional equipment stay with their respective meshes.
                v[3]=n[3];
                break;
            }
        }
    }
}

// NW2E's mirrored 64x32 neck atlas has a column of baked chin shadow
// that runs all the way down to the collar. Keep it under the jaw and
// taper it into the neighbouring skin tone at the shared chest edge.
// Work in the fighter's own CI4 palette, including alternate skin tones.
void softenCollar(Data& tex, const Data& pal) {
    if (tex.size()!=8+32*32 || tex[0]!=63 || tex[1]!=31 || u16(tex,2)!=16 ||
        !(tex[4]&1) || pal.size()<32) return;
    auto sample=[&](int x,int y) { return (tex[8+32*y+x/2] >> (x%2 ? 0 : 4)) & 15; };
    const unsigned collar=u16(pal,2*sample(44,30));
    auto channel=[](unsigned value,int shift) { return int((value>>shift)&31); };
    for (int y=19;y<32;y++) for (int x=54;x<64;x++) {
        const auto source=u16(pal,2*sample(x,y));
        if (channel(source,11)>=channel(collar,11) || !(source&collar&1)) continue;
        const int weight=(y-18)*std::min(x-53,4);
        int best=0, error=INT_MAX;
        for (int i=0;i<16;i++) {
            const unsigned candidate=u16(pal,2*i);
            if (!(candidate&1)) continue;
            int distance=0;
            for (int shift:{11,6,1}) {
                const int delta=52*channel(candidate,shift) -
                    (52-weight)*channel(source,shift) - weight*channel(collar,shift);
                distance+=delta*delta;
            }
            if (distance<error) { best=i; error=distance; }
        }
        auto& byte=tex[8+32*y+x/2];
        const int shift=x%2 ? 0 : 4;
        byte=uint8_t((byte&~(15<<shift)) | (best<<shift));
    }
}

void appearance(Outfit& out, Bytes rom, unsigned type, unsigned id) {
    const unsigned group=id>>8, index=(id&255)-1;
    const unsigned shape = u16(rom, pointer(rom, 0x32598, group) + 2 * index) & 127;
    // 8000B638: kit and face are one-based except zero. Colour bytes
    // count down from one too, but wrap zero to 15 and swap channels.
    const unsigned attire = pointer(rom, pointer(rom,0x37310,group), index) + 4*type;
    auto choice = [&](unsigned i) { return rom[attire+i] ? unsigned(rom[attire+i]-1) : 0u; };
    const unsigned head = pointer(rom, pointer(rom, pointer(rom, 0x33744, group), index), choice(0));
    const unsigned kit = pointer(rom, pointer(rom, pointer(rom, 0x36cf0, shape), choice(1)), 0);
    const unsigned body = pointer(rom, 0x323f0, u16(rom, kit) & 127);
    const unsigned shade = u16(rom, head + 22);
    constexpr unsigned kits[]{6,7,6,8};
    if (id==4 && (shape != 1 || choice(1)!=kits[type] || u16(rom, head + 2) != 0x0a96))
        throw std::runtime_error("DDP attire tables do not match USA Revenge");
    const auto colors = file(rom,0xa51);
    // Stage relative to slot zero. The draw selects the actor’s material bank.
    out.page=base;

    for (unsigned part = 1; part <= 20; ++part) {
        const unsigned feature = part == 4 ? 0 : part == 5 ? 1 : part == 20 ? 2 : 3;
        const unsigned i = feature < 3 ? feature : (part < 4 ? part - 1 : part - 3);
        const unsigned models = feature < 3 ? head : body;
        const unsigned textures = feature < 3 ? head + 6 : kit + 2;
        // A closed mask (Rey) has no separate hair mesh or texture pair.
        if (part==hair && !u16(rom,models+i*2) &&
            !u32(rom,textures+i*4)) continue;
        auto model = file(rom, u16(rom, models + i * 2));
        auto pal = file(rom, u16(rom, textures + i * 4));
        auto tex = file(rom, u16(rom, textures + i * 4 + 2));
        if (feature == 3) dye(colors,(rom[attire+3]-1u)&15,(rom[attire+2]-1u)&15,pal);
        skin(rom, part, shade, pal);
        if (part==neck) softenCollar(tex,pal);
        if (model.size()<8 || ((model[3]>>4) && !joints[part][0]) || ((model[3]&15) && !joints[part][1]))
            throw std::runtime_error("Invalid Revenge weld");
        encode(out, out.parts[part], model, tex, pal, part==neck && id==0x10b);
    }
    if (out.cursor() - out.page > 0x8400 || out.vertices.size() * 4 > vertexStride)
        throw std::runtime_error("DDP model exceeded reserved memory");
    // Sting and Dr. Frank also have collar vertices outside both
    // boundary strips. These use the chest bind space. The host neck
    // has no drawable surface and its matrix can be stale after a cut.
    bindSeams(out);
    weldShirt(out, id==4 && choice(1)==7);
}

template<class T>
T read(const uint8_t* ram, unsigned offset) {
    T v;
    std::memcpy(&v, ram + offset, sizeof(v));
    return v;
}
void write(uint8_t* ram, unsigned offset, uint32_t value) {
    std::memcpy(ram + offset, &value, 4);
}

struct Saved {
    unsigned address, next, counts, vertices, material;
};
thread_local std::array<Saved, 4 * 27> saved;
thread_local unsigned savedCount;

// Match No Mercy's CPU vertex lighting (0x80001B10). The material uses
// SHADE_ALPHA for illumination. A fixed 0xff here would be fullbright.
// Use the owning joint's centre on both sides of a weld so coincident
// vertices with matching normals receive exactly the same illumination.
struct Vec {
    float x, y, z;
    float dot(Vec b) const { return x*b.x + y*b.y + z*b.z; }
    Vec normal() const {
        const float length = std::sqrt(dot(*this));
        if (!(length > 0)) return {};
        return {x / length, y / length, z / length};
    }
};
struct Transform {
    float rows[4][4];
    Vec rotate(Vec v) const {
        auto axis = [&](unsigned n) { return rows[0][n]*v.x + rows[1][n]*v.y + rows[2][n]*v.z; };
        return {axis(0), axis(1), axis(2)};
    }
};
// The upper edge of the abdomen was rigidly attached to the rib cage.
// During the backwards arch in the diamond pose the two joints disagree
// by several units. Skin the shared loop halfway between their transforms.
// Express the result in chest space so all copies still use exactly the
// same RSP matrix. No change to the actual skeleton or collision poses.
void skinTorso(uint8_t* r, unsigned base, const Outfit& outfit,
               const Transform& lower, const Transform& upper) {
    for (const auto& ring:outfit.torsoRings) {
        const auto* src=outfit.vertices.data()+ring.front()/4;
        const Vec local{float(int16_t(src[0]>>16)),float(int16_t(src[0])),float(int16_t(src[1]>>16))};
        auto a=lower.rotate(local), b=upper.rotate(local);
        const Vec delta{a.x-b.x+lower.rows[3][0]-upper.rows[3][0],
                        a.y-b.y+lower.rows[3][1]-upper.rows[3][1],
                        a.z-b.z+lower.rows[3][2]-upper.rows[3][2]};
        if (!(delta.dot(delta)<24*24)) continue;
        auto mix=[&](unsigned row, float original) -> uint32_t {
            const auto* v=upper.rows[row];
            const Vec axis{v[0],v[1],v[2]};
            const float len2=axis.dot(axis);
            if (!(len2>.01f && len2<100.f)) return uint16_t(int16_t(original));
            return uint16_t(std::lround(original+.5f*axis.dot(delta)/len2));
        };
        const unsigned xy=(mix(0,local.x)<<16)|mix(1,local.y);
        const unsigned z=(mix(2,local.z)<<16)|(src[1]&65535);
        for (auto address:ring) {
            write(r,base+address,xy);
            write(r,base+address+4,z);
        }
    }
}

struct Lighting {
    Vec direction;
    float diffuse, ambient;
    Lighting(const uint8_t* ram, unsigned node, const Transform& m) {
        const auto light = read<Vec>(ram, 0x62b58);
        const auto c = m.rotate(read<Vec>(ram, node + 12));
        direction = Vec{light.x - m.rows[3][0] - c.x, light.y - m.rows[3][1] - c.y,
                        light.z - m.rows[3][2] - c.z}.normal();
        diffuse = read<float>(ram, 0x62b50);
        ambient = read<float>(ram, 0x62b54);
    }
    uint8_t shade(const Transform& m, uint32_t vertex) const {
        const Vec n{float(int8_t(vertex >> 24)), float(int8_t(vertex >> 16)), float(int8_t(vertex >> 8))};
        const float cosine = std::max(0.f, direction.dot(m.rotate(n).normal()));
        const float intensity = ambient + diffuse * cosine;
        if (!std::isfinite(intensity) || (diffuse == 0 && ambient == 0)) return 255;
        return uint8_t(std::clamp(intensity, 0.f, 255.f));
    }
};

#include "escort.inc"

void draw(uint8_t* ram, unsigned slot, unsigned parity, const Outfit& profile) {
    std::array<uint32_t, 28> nodes{};
    for (unsigned i = 1; i < nodes.size(); ++i) {
        unsigned actor = 0x91cc0 + (28 * slot + i) * 0xdc;
        unsigned node = read<uint32_t>(ram, actor + 0x14) - 0x80000000u;
        if (node >= 0x400000 - 0xb8 || node % 8 || read<uint32_t>(ram, node + 4) != 0x80000000u + actor) {
            if (i < hair && i != neck) return;
            continue;
        }
        nodes[i] = node;
    }

    // The fourth slot uses the space after its own materials in page 0x76. Keep the
    // previous task's vertex colours untouched until its parity is reused.
    const unsigned verts = slot == 3 ? vertexLast + parity * vertexStride :
                           vertexBase + (slot * 2 + parity) * vertexStride;
    std::memcpy(ram + verts, profile.vertices.data(), profile.vertices.size() * 4);
    std::array<Transform, hair> matrices{};
    for (unsigned i = 1; i < hair; ++i) {
        const unsigned actor = 0x91cc0 + (28 * slot + i) * 0xdc;
        matrices[i] = read<Transform>(ram, actor + 0x5c);
    }
    unsigned pos = scripts + (slot * 2 + parity) * scriptStride;
    auto put = [&](uint32_t a, uint32_t b) {
        write(ram, pos, a);
        write(ram, pos + 4, b);
        pos += 8;
    };
    std::array<unsigned, hair> jointReads{};
    auto mesh = [&](unsigned i, bool last) {
        const auto& p = profile.parts[i];
        unsigned start = 0;
        auto vertices = [&](unsigned joint, unsigned n) {
            if (!n) return;
            const Lighting light(ram, nodes[joint], matrices[joint]);
            for (unsigned j = start; j < start + n; ++j) {
                unsigned address = p.vertices + 16 * j + 12;
                ram[verts + address] = light.shade(matrices[joint], profile.vertices[address / 4]);
            }
            ++jointReads[joint];
            put(0xdc38000e, nodes[joint] + 0x38 + 0x40 * parity);
            put(0xdb0c0000, 0x10000);
            while (n) {
                unsigned k = std::min(n, 32u);
                put(0x01000000 | (k << 12) | ((start + k) << 1), verts + p.vertices + start * 16);
                start += k;
                n -= k;
            }
        };
        vertices(joints[i][0], p.high);
        vertices(joints[i][1], p.low);
        vertices(i==neck ? chest : i==hair ? headJoint : i, p.count - p.high - p.low);
        put(last ? 0xde010000 : 0xde000000, p.material - slot * 0x10000);
    };
    const bool trunk = megamix::layers::entrance.load(std::memory_order_relaxed);
    if (trunk) skinTorso(ram,verts,profile,matrices[2],matrices[chest]);
    // The hall and guards are the background of a painter-sorted group.
    // A fixed chest attachment could repaint a limb whenever sort order
    // changed. Prefix the first submitted, visible piece of this actor.
    unsigned backdrop=0, firstPart=chest;
    if (slot==0 && (layers::corridorFrame>=0 || layers::cableFrame>=0)) {
        backdrop=layers::cableFrame>=0 ? escort::cable(ram,parity,matrices,layers::cableFrame)
                                       : escort::assemble(ram,parity,matrices,layers::corridorFrame);
        const unsigned count=read<uint16_t>(ram,0x619b4^2);
        for (unsigned j=0; j<count && j<(0x62b50-0x61d40)/4; ++j) {
            const auto node=read<uint32_t>(ram,0x61d40+4*j)-0x80000000u;
            unsigned i=1;
            while (i<hair && (!node || nodes[i]!=node || i==neck || (trunk && i==2))) ++i;
            if (i<hair) { firstPart=i; break; }
        }
    }
    // Keep the game's draw order. Temporary node links are restored once
    // the game has emitted this group, before the simulation can use them.
    for (unsigned i = 1; i < nodes.size(); ++i) {
        const unsigned node = nodes[i];
        if (!node) continue;
        saved[savedCount++] = {node, read<uint32_t>(ram, node + 8), read<uint32_t>(ram, node + 44),
            read<uint32_t>(ram, node + 48), read<uint32_t>(ram, node + 52)};
        write(ram, node + 8, 0);
        write(ram, node + 44, 0);
        write(ram, node + 48, 0);
        // The lower and upper trunk share a ring of eight vertices.
        // Submit them together through the chest during entrances. Two
        // independent sort centres used to let a raised arm split the
        // logo, although both halves have the same seam coordinates.
        const bool drawPart = i < hair && i != neck && !(trunk && i==2);
        write(ram, node + 52, drawPart ? 0x80000000 + pos : 0);
        if (!drawPart) continue;
        // Keep the collar and its end joints together. Submit the whole
        // assembly through the face node even when the stock costume omits
        // a connector or hair draw. No extra pose or interpolation state.
        if (i==firstPart && backdrop) put(0xde000000,backdrop);
        if (i==chest && trunk) mesh(2,false);
        if (i == headJoint) {
            mesh(neck, false);
            if (profile.parts[hair].material) mesh(hair, false);
        }
        mesh(i, true);
    }
    // No Mercy paints back to front without a depth buffer. In a
    // dialogue close-up the stock head's sort centre can fall behind
    // the chest. Each imported list loads its own matrices, so swap
    // only these two submissions within the same group. The mic and
    // hands keep their original position in the draw order.
    auto faceBeforeBody = [&]() {
        if (read<uint32_t>(ram, nodes[headJoint]) != read<uint32_t>(ram, nodes[chest])) return false;
        // Only swap visible nodes. A culled chest must never hide the face.
        constexpr unsigned order = 0x61d40;
        const auto size = read<uint16_t>(ram, 0x619b4 ^ 2);
        if (size > (0x62b50 - order) / 4) return false;
        bool face = false;
        for (unsigned j=0; j<size; ++j) {
            const auto node = read<uint32_t>(ram, order+4*j) - 0x80000000u;
            if (node == nodes[chest]) return face;
            if (node == nodes[headJoint]) face = true;
        }
        return false;
    };
    if (nomercy::storyScreen(read<uint16_t>(ram, 0x457a4 ^ 2)) && faceBeforeBody()) {
        const unsigned face = nodes[headJoint] + 52, body = nodes[chest] + 52;
        const uint32_t original = read<uint32_t>(ram, face);
        write(ram, face, read<uint32_t>(ram, body));
        write(ram, body, original);
    }
    // The outer node consumes the normal upload. Each skinned group
    // inside our display list then reuses one of those joint matrices.
    for (unsigned i = 1; i < jointReads.size(); ++i)
        if (jointReads[i]) wcw_interp_retain_joint(0x80000000u + nodes[i] + 0x38 + 0x40 * parity, jointReads[i]);
}
} // namespace

bool backstageReady() {
    return !escort::set.bank.gfx.empty();
}

bool loadBackstage(std::span<const uint8_t> rom) {
    if (backstageReady()) return true;
    try {
        escort::Resources next;
        next.load(rom);
        escort::set=std::move(next);
        return true;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"[megamix] No Mercy hallway unavailable: %s\n",e.what());
        return false;
    }
}

namespace {
// The original Sting bat consists of two crossed 80-unit strips. NW2E
// uses the same length and local origin as the Rev 1 pickup but the
// barrel runs down the long axis of a 32x64 texture. Keep both sets of
// original UVs. The guest still owns pickup physics and grip transforms.
constexpr unsigned batPage=0x7af000, batVertices=batPage+0xc00, batDraw=batPage+0xd00;
Outfit blackBat;
Outfit importBat(Bytes rom) {
    Outfit bat;
    bat.page=batPage;
    for (unsigned i=0; i<2; ++i) {
        auto model=file(rom, i?0x404:0x401);
        auto tex=file(rom,0x403), pal=file(rom,0x402);
        if (model.size()!=52 || model[1]!=4 || model[2]!=4 ||
            tex.size()!=1032 || tex[0]!=31 || tex[1]!=63 || pal.size()!=32)
            throw std::runtime_error("Unexpected Revenge bat");
        encode(bat,bat.parts[i],model,tex,pal);
    }
    if (bat.cursor()>batVertices || bat.vertices.size()*4>batDraw-batVertices)
        throw std::runtime_error("Bat exceeds prop allocation");
    return bat;
}
}

// Called on Rev 1's bat assembly path. Choose the material for this
// particular instance only. Once equipped its node follows drops and
// pickups without changing the shared weapon cache.
extern "C" uint32_t nm_sting_bat(uint8_t* r,unsigned item,unsigned slot,
                                  unsigned live,unsigned original) {
    if (item || !ddp || blackBat.gfx.empty() || slot>=8) return original;
    unsigned player=read<unsigned>(r,live ? 0x16ae10+slot*180+8 : 0x133b94);
    if (player>=4 || roster::resolve(read<unsigned>(r,0xa4038+4*player))!=Wrestler::Sting ||
        !(read<unsigned>(r,0xa8958+4*player)&1)) return original;
    const auto& bat=blackBat;
    std::memcpy(r+batPage,bat.gfx.data(),4*bat.gfx.size());
    std::memcpy(r+batVertices,bat.vertices.data(),4*bat.vertices.size());
    const uint32_t draw[]{
        0x01004008,batVertices,0xde000000,bat.parts[0].material,
        0x01004008,batVertices+64,0xde000000,bat.parts[1].material,
        0xdf000000,0};
    std::memcpy(r+batDraw,draw,sizeof(draw));
    return 0x80000000u+batDraw;
}

bool loadRevengeDdp(std::span<const uint8_t> rom) {
    try {
        if (rom.size() != 0x1000000 || u32(rom, 0x3b) != 0x4e573245)
            throw std::runtime_error("Expected a Revenge USA cartridge");
        Page next;
        for (unsigned n=0;n<next.size();++n) {
            const auto& def=roster::imports[n];
            const auto directory=pointer(rom,0x39664,def.source>>8);
            const unsigned params=u16(rom,directory+2*((def.source&255)-1));
            if (params+2!=def.moves) throw std::runtime_error("Wrong NW2E moveset");
            auto profile = std::make_unique<Fighter>();
            size_t graphics = 0;
            for (unsigned i=0;i<profile->outfits.size();++i) {
                auto& gear=profile->outfits[i];
                appearance(gear,rom,i,def.source);
                graphics += (gear.gfx.size()+gear.vertices.size())*4;
            }
            profile->parameters = file(rom, params);
            profile->damage = file(rom, params+1);
            profile->moves = file(rom, params+2);
            if (profile->parameters.size() != 64 || profile->damage.size() != 24 * 279 ||
                profile->moves.size() != 2 * 763) throw std::runtime_error("DDP move table dimensions");
            auto load = [&](unsigned id) {
                if (profile->motions.contains(id)) return;
                auto bytes = file(rom, id);
                if (bytes.size() < 102 || (bytes.size() - 4) % 98 || !u16(bytes, 2) ||
                    u16(bytes, 2) > 2 * ((bytes.size() - 4) / 98))
                    throw std::runtime_error("Invalid DDP animation");
                profile->motions.emplace(id, std::move(bytes));
            };
            for (unsigned i = 0; i < profile->moves.size(); i += 2) {
                unsigned motion = u16(profile->moves, i);
                if (motion) load(0x110b + motion);
            }
            load(def.stage);
            load(def.salute);
            if (u16(profile->moves,700)+0x110b!=def.stage ||
                u16(profile->moves,n ? 704 : 702)+0x110b!=def.salute)
                throw std::runtime_error("Invalid WCW entrance row");
            if (std::any_of(std::begin(cutter::moves),std::end(cutter::moves),
                    [n](auto& spec){return spec.owner==n;}))
                profile->cutter.load(rom,profile->moves,profile->motions,n);
            // The 1971/1972 entries in Konnan's rear-corner bank are
            // placeholders. Their counter entries still point at 1966/1968.
            // Keep this whole command family (including generated odd
            // commands) on the host's coordinated attack/response rules.
            auto field=[&](unsigned k){ return 0x110bu+u16(profile->moves,2*k); };
            profile->nativeRearCorner=(field(225)==0x1971 && field(226)==0x1972) ||
                                      (field(229)==0x1971 && field(230)==0x1972);
            if (n) {
                for (auto& row:pageRules) {
                    auto offset=u16(profile->moves,2*row.field);
                    if (offset && !profile->motions.contains(0x110b+offset))
                        throw std::runtime_error("Missing source action");
                    profile->master[row.command]=row.master[n-1];
                    profile->redirects[row.command]=cutter::extension(
                        profile->moves,row.field,row.master[n-1]);
                }
            } else {
                for (const auto& b : ddpBindings) {
                    const unsigned ft = 0x110b + u16(profile->moves, 2 * b.sourceIndex);
                    if (ft != b.sourceFile || !profile->motions.contains(ft))
                        throw std::runtime_error("DDP source move binding mismatch");
                    profile->actions[b.command] = &b;
                    profile->master[b.command] = b.masterIndex;
                    profile->redirects[b.command] = cutter::extension(
                        profile->moves,b.sourceIndex,b.masterIndex);
                }
            }
            std::fprintf(stderr,"[megamix] %s NW2E %04x, four attires, %zu motions, %zu bytes graphics\n",
                         def.name,def.moves,profile->motions.size(),graphics);
            next[n]=std::move(profile);
        }
        blackBat=importBat(rom);
        fighters=std::move(next);
        return true;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "[megamix] WCW import failed: %s\n", e.what());
        fighters={};
        return false;
    }
}

std::span<const uint8_t> ddpMotion(unsigned id) {
    if (!ddp) return {};
    for (auto& f:fighters)
        if (auto it=f->motions.find(id); it!=f->motions.end()) return it->second;
    return {};
}
std::span<const uint8_t> ddpMoveset() { return ddp ? Bytes(ddp->moves) : Bytes{}; }
std::span<const uint8_t> ddpDamage() { return ddp ? Bytes(ddp->damage) : Bytes{}; }
std::span<const uint8_t> ddpParameters() { return ddp ? Bytes(ddp->parameters) : Bytes{}; }
} // namespace megamix

// USA Rev 1 0x8013CBAC expands a packed moveset into four match-local
// tables. Intervene after the stock command has been decoded but *before*
// the engine derives its metadata and follow-up chain. The master tables,
// templates and saved records are never written here.
extern "C" uint32_t nm_ddp_move(const uint8_t* ram, uint32_t player, uint32_t command, uint32_t original) {
    using namespace megamix;
    if (!ddp || player >= 4 || !usesDdpMoves(player) || command >= ddp->actions.size()) return original;
    // No Revenge mapping for the walk. Keep the standard walk instead of
    // borrowing a named wrestler's signature gait from the bridge template.
    if (command == 225 && read<uint16_t>(ram, (0x15a700 + 2 * 0x3e94) ^ 2) == 0x4468 - 0x3322 &&
        read<uint16_t>(ram, (0x162a90 + 2 * 0x3e94) ^ 2) < 2136)
        return 0x3e94;
    if (const auto slot=importMoves(player)) {
        const auto id=fighters[slot]->master[command];
        if (!id || read<uint16_t>(ram,(0x162a90+2*id)^2)>=2136) return original;
        const auto offset=read<uint16_t>(ram,(0x15a700+2*id)^2);
        return offset<0x4474-0x3322 ? id : original;
    }
    const auto* b = ddp->actions[command];
    if (!b) return original;

    // 0x1F0 and 0x1F1 have parallel animation-offset and damage columns.
    // Fail closed if a nonstandard table is active, including in other overlays.
    const unsigned offset = b->masterIndex * 2;
    const auto animation = read<uint16_t>(ram, (0x15a700 + offset) ^ 2);
    const auto damage = read<uint16_t>(ram, (0x162a90 + offset) ^ 2);
    if (animation + 0x3322 != b->nativeFile || damage >= 2136) return original;
    return b->masterIndex;
}

// Finish the match-local profile after the host generates its dependent commands.
extern "C" void nm_ddp_check_moves(uint8_t* ram, uint32_t player) {
    using namespace megamix;
    if (!ddp || player >= 4 || !usesDdpMoves(player)) return;
    // The donor record is unpacked. Apply only the fields for which both
    // games use the same calculation. The command-owner guard above must run
    // for every reload (including tag substitutions and Rumble entrants).
    // Use byte addressing on this word-swapped bank, never the saved CAW.
    const auto& stats=fighters[importMoves(player)]->parameters;
    auto assign=[&](unsigned to,unsigned from) {
        ram[(0x9fe78+player*64+to)^3]=stats[from];
    };
    // NW2E 0x0C98B4 / NW4E rev 1 0x19CEDC, three-way control selector.
    assign(0,4);
    // Same subtraction from 15 in the damage calculation at AA964 / 17DDD8.
    assign(2,0);
    // A9DDC / 17D3A8, five offensive and five defensive ratings.
    for (unsigned k=0;k<10;++k) assign(10+k,5+k);
    // 9DD3C / 1630CC, physical class is divided into groups of three.
    assign(21,24);
    unsigned bound = 0;
    if (const auto slot=importMoves(player)) {
        for (const auto& row:revenge::pageRules)
            bound+=read<uint16_t>(ram,(0x8fa70+player*0x448+2*row.command)^2)==row.master[slot-1];
        std::fprintf(stderr,"[megamix] %s P%u %u/%zu actions\n",roster::imports[slot].name,
                     player+1,bound,std::size(revenge::pageRules));
        return;
    }
    for (const auto& b : revenge::ddpBindings) {
        const unsigned offset = 0x8fa70 + player * 0x448 + 2 * b.command;
        if (read<uint16_t>(ram, offset ^ 2) == b.masterIndex) ++bound;
    }
    std::fprintf(stderr, "[megamix] DDP P%u %u/%zu actions\n",
                 player + 1, bound, std::size(revenge::ddpBindings));
}

// The game skips matrix packing when a body part leaves the frustum.
// A visible imported seam can still reference that joint (e.g. the hip
// reads the knee during a microphone close-up). Preserve culling and draw
// order, but supply the active task with the joint's current matrix.
extern "C" int nm_ddp_joint_needed(uint32_t actor) {
    constexpr unsigned stride = 0xdc, parts = 28;
    const unsigned offset = actor - 0x80091cc0u;
    if (offset >= 4 * parts * stride || offset % stride) return false;
    const unsigned part = offset / stride;
    return part % parts && part % parts < 20 && megamix::drawDdp(part / parts);
}

extern "C" void nm_ddp_draw_begin(uint8_t* ram, uint32_t parity) {
    using namespace megamix;
    if (!ddp || parity > 1 || savedCount) return;
    for (unsigned i = 0; i < 4; ++i) {
        if (!drawDdp(i)) continue;
        // Two players can both wear Type 1 with completely different
        // textures. Rebase only material pointers, never texture words.
        const auto& gear=fighters[importModel(ram,i)]->outfits[ddpAttire(ram,i)];
        const unsigned bias=i*0x10000, page=gear.page-bias;
        std::memcpy(ram+page,gear.gfx.data(),gear.gfx.size()*4);
        for (auto& p:gear.parts) if (p.material) {
            const auto first=p.material-gear.page;
            for (unsigned j:{5u,11u}) {
                const auto offset=first+j*8;
                write(ram,page+offset+4,gear.gfx[offset/4+1]-bias);
            }
        }
        draw(ram, i, parity, gear);
    }
}

extern "C" void nm_ddp_draw_end(uint8_t* ram) {
    using namespace megamix;
    while (savedCount) {
        const auto& s = saved[--savedCount];
        write(ram, s.address + 8, s.next);
        write(ram, s.address + 44, s.counts);
        write(ram, s.address + 48, s.vertices);
        write(ram, s.address + 52, s.material);
    }
}

// 800EC698 selects a move on the live actor, after resolving the input
// and the player-specific combat rule pointer. 80130878 requests its two
// tracks, including the defender's even when the defender isn't DDP.
extern "C" uint32_t nm_finisher_action(unsigned tableOffset, unsigned command, unsigned original) {
    using namespace megamix;
    constexpr unsigned stride=0x448;
    if (ddp && tableOffset<stride*4 && !(tableOffset%stride) && usesDdpMoves(tableOffset/stride)) {
        const auto slot=importMoves(tableOffset/stride);
        const auto& profile=*fighters[slot];
        if (profile.nativeRearCorner && command>=130 && command<=139) return original;
        if (command<profile.redirects.size() && original==profile.master[command] &&
            profile.redirects[command]) return profile.redirects[command];
        const auto& commands=profile.moves;
        for (auto route:cutter::routes) {
            if (command!=route.command || original!=route.master) continue;
            const auto& spec=cutter::moves[route.pair];
            // Rear corner directions share a US rule. Read the actual
            // direction and its counter, not the first corner in the bank.
            unsigned field=spec.sourceIndex;
            if (command>=130 && command<=139) {
                constexpr unsigned corner[]{217,219,221,223,225,227,229,231,225,229};
                field=corner[command-130];
            }
            if (u16(commands,2*field)+0x110b!=spec.actor.file) continue;
            if (spec.other.file && u16(commands,2*(field+1))+0x110b!=spec.other.file) continue;
            return cutter::action+2*route.pair;
        }
    }
    return original;
}
extern "C" uint32_t nm_finisher_track(unsigned action, unsigned side) {
    using namespace megamix;
    const unsigned shared=action-cutter::sharedAction;
    if (shared<std::size(cutter::shared)) {
        const auto& clip=cutter::shared[shared];
        if (!ddp || side>unsigned(clip.receiver!=0)) return 0x2dde;
        return clip.native+side;
    }
    if (cutter::index(action)>=cutter::count) return 0;
    if (!ddp || (action&1)) return 0x2dde;
    const auto start=cutter::move(action).contact;
    // 80125D00 asks for the running wind-up. On contact 80129FE0
    // chooses offset 1 (aligned) or 3 (opposite direction). Only the
    // aligned pair is a Revenge move. Keep the original miss and turn.
    if (start && (side==0 || side==3 || side==4)) {
        for (auto route:cutter::routes)
            if (route.pair==cutter::index(action)/2) return route.native+side;
    }
    if (side-start<2 && cutter::track(action+side-start)) return action+side-start;
    return 0x2dde;
}
extern "C" uint32_t nm_finisher_events(uint8_t* r,unsigned id) {
    using namespace megamix;
    if (!ddp || !cutter::track(id)) return 0;
    unsigned side=uint16_t(id)-cutter::action;
    unsigned at=cutter::eventAddress(id);
    const auto& data=fighters[cutter::move(id).owner]->cutter.effects[side];
    for (unsigned i=0;i<data.size();++i) r[(at+i)^3]=data[i];
    return 0x80000000u+at;
}
