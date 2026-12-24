// WCW Monday Nitro. The USA Rev 1 stage loader builds display lists, texture
// cache entries and the RT scene from a venue-specific pair of ID arrays.
// Give the extension its own arrays and cache keys. The game ROM, ordinary
// file table, RAW and save data remain unmodified.
#include "nitro.h"
#include "stage_movie.h"
#include "venue.h"
#include "registry.h"
#include "revenge_files.h"

#include <algorithm>
#include <cmath>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <utility>
#include <fstream>
#include <string>
#include <vector>

namespace {
using Blob = std::vector<uint8_t>;
using Files = std::array<Blob, 0x500>;
constexpr uint32_t heap = 0x807a0000;
constexpr uint16_t first = 0x7000;
constexpr uint16_t vfile(unsigned revengeId) { return first + (revengeId - 0x2e0); }
constexpr uint16_t aisle = 0x70e0, wings = 0x70e2, ringside = 0x70e4;
constexpr uint16_t rail = 0x70e6;
constexpr uint16_t pose = 0x70a0;
constexpr uint16_t badge = megamix::venue::badge;
constexpr uint16_t pad = 0x70f0, post = 0x70f2, postLink = 0x70f4;
constexpr uint16_t logo = vfile(0x36b);
Files files;
constexpr uint16_t survivor=0x7138;
std::array<Blob,6> survivorParts;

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

// The six local broadcast packs are independent of the ROM. Missing or
// incomplete samples leave the existing venue art intact. Never cache
// substituted bytes under the cartridge's RAW IDs.
constexpr unsigned panelBytes=2096, panelCount=4, stageBytes=32+40*960;
constexpr unsigned layout=heap+0x3000, panels=layout+0x80, picture=heap+0x5400;
static_assert(panels+panelCount*panelBytes<=picture && picture+stageBytes<=heap+0xf000);
struct Broadcast { Blob label,stage; };
std::array<Broadcast,megamix::venue::eventCount> broadcast;
unsigned eventIndex() {
    return megamix::isSuperBrawl() ? 5 : megamix::isStarrcade() ? 4 :
        megamix::isBash() ? 3 : megamix::isSouledOut() ? 2 : megamix::isHavoc() ? 1 : 0;
}
void loadBroadcast() {
    for (unsigned i=0;i<broadcast.size();i++) {
        const std::string root=std::string("assets/megamix/broadcast/")+megamix::venue::events[i].slug;
        auto read=[&](const char* suffix,unsigned size) {
            Blob bytes(size);
            std::ifstream in(root+suffix,std::ios::binary);
            if (!in.read(reinterpret_cast<char*>(bytes.data()),size) || in.peek()!=EOF) bytes.clear();
            return bytes;
        };
        auto& item=broadcast[i];
        item.stage=read(".stage",stageBytes);
        item.label=read(".plate",panelCount*panelBytes);
        for (unsigned j=0;j<panelCount && !item.label.empty();j++) {
            constexpr uint8_t ci4[]{'T','E','X',0,0,64,0,64,4,2,0,16};
            if (std::memcmp(item.label.data()+j*panelBytes,ci4,sizeof(ci4))) item.label.clear();
        }
    }
}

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

// Revenge stores the close-up set in two multi-file archives, separate
// from the small ringside set. One holds N64 Vtx / triangle lists, the
// other holds the materials and the event graphics for the lower third.
constexpr unsigned material = 0x70c8;
constexpr unsigned walkFloor = 0x70da, matchFloor = 0x70db, approach = 0x70dc;
constexpr unsigned walkRails = 0x70dd, towerLight = 0x70de, returnRamp = 0x70df;
constexpr unsigned closeParts = 31;

using megamix::revenge::Bytes;
Bytes member(Bytes bank, unsigned index, unsigned count) {
    using namespace megamix::revenge;
    if (index>=count || u32(bank,0)!=count) throw std::runtime_error("Unknown Nitro archive");
    const auto start=u32(bank,4+index*4);
    const auto end=index+1<count ? u32(bank,8+index*4) : bank.size();
    if (start<4+count*4 || start>=end || end>bank.size())
        throw std::runtime_error("Bad Nitro stage part offset");
    return bank.subspan(start,end-start);
}

// The WCW letters have separate sides, plinths and front surfaces.
// The last few triangles of each front restart their own vertex cache.
struct Batch {
    unsigned mesh, surface, vertex=0, face=0, vertices=0, faces=0;
};
constexpr Batch batches[] = {
    {0,0}, {2,2}, {4,2}, {32,8}, {34,10}, {36,10},
    {24,4},{26,4},{28,4},{18,4},{20,4},{22,4},
    {12,4},{14,4},{16,4},{6,4},{8,4},{10,4},{30,6},
    {44,12},{54,12},{38,14},{40,14},{42,14},{48,14},{50,14},{52,14},
    {46,16,0,0,31,21},{46,16,31,21,5,3},{56,16,0,0,30,22},{56,16,30,22,4,2}
};
static_assert(std::size(batches)==closeParts && pose+closeParts<=badge);

void vertex(Blob& model,int x,int y,int z,int u,int v,int level) {
    const int scale=model[0]+1;
    auto coord=[&](int p,unsigned axis) {
        int value=int(std::lround(double(p)/scale))-16*int8_t(model[4+axis]);
        if (value < -128 || value > 127) throw std::runtime_error("Nitro stage coordinate overflow");
        return uint8_t(value);
    };
    if (u<0 || u>255 || v<0 || v>255 || model[1]>=32)
        throw std::runtime_error("Invalid Nitro stage vertex");
    const auto c=uint8_t(level);
    model.insert(model.begin()+8+8*model[1],{coord(x,0),coord(y,1),coord(z,2),uint8_t(u),uint8_t(v),c,c,c});
    ++model[1];
}

Blob closeMesh(Bytes bank, Batch part) {
    using namespace megamix::revenge;
    auto v=member(bank,part.mesh,58), f=member(bank,part.mesh+1,58);
    unsigned nv=part.vertices ? part.vertices : v.size()/16;
    unsigned nf=part.faces ? part.faces : f.size()/4;
    if ((v.size()%16) || f.size()%4 || nv>32 || nf>40 ||
        part.vertex+nv>v.size()/16 || part.face+nf>f.size()/4)
        throw std::runtime_error("Unsupported Nitro vertex batch");
    // Fit the 3000-unit floor to a 900-unit deck. Select a local origin
    // for each compact mesh so the letter edges retain two-unit precision.
    int scale=part.mesh==0 ? 5 : 2;
    Blob mesh={uint8_t(scale-1),0,0,0,0,0,0,0};
    auto world=[&](unsigned i,unsigned axis) {
        auto pos=[&](unsigned a) { return 0.30*int16_t(u16(v,(part.vertex+i)*16+2*a)); };
        // On No Mercy's stage each side wall starts at |x|=180,
        // z=-120 (segments 12e and 134). Rotate each plinth and its
        // letters together against that wall so the playable side
        // lanes remain clear. Use the very same set for the walkout.
        if (part.mesh>=38 && axis!=1) {
            const double x=std::abs(pos(0)), z=pos(2)+40;
            const double along=(x-z-222)*std::sqrt(0.5);
            const double behind=(x+z-70)*std::sqrt(0.5);
            return int(std::lround(axis==0 ? std::copysign(180+along,pos(0)) : behind-120));
        }
        return int(std::lround(pos(axis)))+(axis==2 ? 40 : 0);
    };
    for (unsigned a=0;a<3;++a) {
        int lo=world(0,a),hi=lo;
        for (unsigned i=1;i<nv;i++) {
            lo=std::min(lo,world(i,a));
            hi=std::max(hi,world(i,a));
        }
        mesh[4+a]=uint8_t(std::lround(double(lo+hi)/(32*scale)));
    }
    for (unsigned i=0;i<nv;i++) {
        unsigned p=16*(i+part.vertex);
        const int u=int16_t(u16(v,p+8))/32, t=int16_t(u16(v,p+10))/32;
        const int bias=part.surface==4 ? 1 : (part.surface==12 || part.surface==14 ? 65 : 129);
        // No Mercy's stage uses vertex colours. Bake the donor normals
        // into a soft overhead key, leaving the emissive signs at full tint.
        int light=255;
        if (part.surface==4 || part.surface>=12) {
            light=std::clamp(182+(int8_t(v[p+13])-int8_t(v[p+14]))/2,90,255);
            if (part.surface==12) light=light*3/5;
        }
        vertex(mesh,world(i,0),world(i,1),world(i,2),u-bias,t-129,light);
    }
    for (unsigned i=0;i<nf;i++) {
        const unsigned at=4*(part.face+i);
        for (unsigned k=0;k<3;k++) {
            const auto index=f[at+k];
            if (index>=nv) throw std::runtime_error("Bad Nitro triangle index");
            mesh.push_back(index);
        }
        ++mesh[2];
    }
    return mesh;
}

// Carry the grid to both edges of No Mercy's playable stage and down
// to the stock return trigger. Entrances continue on the flat aisle.
void strip(Blob& b,int left,int right,int z0,int z1,int y0,int y1,int shade) {
    unsigned i=b[1];
    vertex(b,left,y1,z1,0,127,shade);
    vertex(b,left,y0,z0,0,0,shade);
    vertex(b,right,y0,z0,127,0,shade);
    vertex(b,right,y1,z1,127,127,shade);
    for (auto j:{0,2,1,2,0,3}) b.push_back(uint8_t(i+j));
    b[2]+=2;
}

void loadCloseup(Files& target, Bytes rom) {
    using namespace megamix::revenge;
    auto bank=megamix::revenge::file(rom,0x3e), textures=megamix::revenge::file(rom,0x3f);
    for (unsigned i=0;i<18;i+=2) {
        auto p=member(textures,i,21), t=member(textures,i+1,21);
        if (p.size()!=32 || t.size()<8 || u16(t,2)!=16 || t[6]>7 || t[7]>7 ||
            t.size()!=8+(1u<<(t[6]+t[7]))/2) throw std::runtime_error("Invalid Nitro material");
        file(target,material+i)={p.begin(),p.end()};
        auto& tex=file(target,material+i+1);
        tex={t.begin(),t.end()};
        tex[0]=(1<<tex[6])-1;
        tex[1]=(1<<tex[7])-1;
    }
    for (unsigned i=0;i<closeParts;i++) file(target,pose+i)=closeMesh(bank,batches[i]);

    Blob wings={9,0,0,0,0,0,0,0};
    strip(wings,-1040,-450,-440,220,0,0,132);
    strip(wings,450,1040,-440,220,0,0,132);
    file(target,walkFloor)=wings;
    // The playable room is level to z=-540. Its original exit falls
    // 200 units over the next 500. Retain that contact surface here.
    strip(wings,-450,450,-440,220,0,0,255);
    strip(wings,-210,210,-540,-440,0,0,215);
    file(target,matchFloor)=wings;
    Blob path={9,0,0,0,0,0,248,0};
    strip(path,-150,150,-1770,-540,0,0,172);
    file(target,approach)=path;
    path={9,0,0,0,0,0,0,0};
    strip(path,-210,210,-1040,-540,-200,0,180);
    file(target,returnRamp)=path;

    // The tower bulbs use the distant set's own five-lamp texture.
    // Place both strips in the stage geometry in front of the uprights.
    Blob bulbs={1,0,0,0,0,5,0,0};
    for (int x : {-158,158}) {
        const int i=bulbs[1];
        vertex(bulbs,x+30,28,8,0,127,255);
        vertex(bulbs,x-30,28,8,31,127,255);
        vertex(bulbs,x-30,300,8,31,0,255);
        vertex(bulbs,x+30,300,8,0,0,255);
        for (int j:{0,1,2,2,3,0}) bulbs.push_back(uint8_t(i+j));
        bulbs[2]+=2;
    }
    file(target,towerLight)=std::move(bulbs);
}

void stageList(std::array<Part,73>& out,bool fighting) {
    out[0]={uint16_t(fighting?matchFloor:walkFloor),material};
    out[1]={uint16_t(fighting?returnRamp:approach),material};
    out[closeParts+2]={towerLight,vfile(0x36f)};
    if (!fighting && !file(files,walkRails).empty()) out[closeParts+3]={walkRails,rail};
    for (unsigned i=fighting?1:0;i<closeParts;i++)
        out[i+2]={uint16_t(pose+i),uint16_t(material+batches[i].surface)};
}

Blob localFile(Bytes rom, unsigned id) {
    using namespace megamix::revenge;
    const auto index=0x16c31d8+4*(id-1);
    const auto start=u32(rom,index), end=u32(rom,index+4)&~1u;
    if ((start&~1u)>=end || end>0x16c31d8-0x1bd150 || 0x1bd150+end>rom.size())
        throw std::runtime_error("Invalid No Mercy venue file offset");
    auto s=rom.subspan(0x1bd150+(start&~1u),end-(start&~1u));
    return start&1 ? decompress(s) : Blob(s.begin(),s.end());
}

// In arena space 581 is drawn from the aisle origin at +1500. Preserve
// its vertices, shading, winding and UVs in the close-up. A model's
// signed origin is measured in 16 steps of the model scale.
Blob closeRails(Bytes rom) {
    auto model=localFile(rom,0x581);
    if (model.size()!=8+20*8+16*3 || model[0]!=9 || model[1]!=20 ||
        model[2]!=16 || model[6]!=0xff)
        throw std::runtime_error("Unexpected No Mercy aisle rail");
    constexpr int shift=1500-megamix::nitroStageOffset;
    static_assert(shift % 160 == 0);
    model[6]=uint8_t(int8_t(model[6])+shift/160);
    return model;
}

// The venue names are pre-rendered CI4 artwork. Assemble the same
// typeface, weight and alpha from letters in the local No Mercy labels.
Blob menuLabel(std::span<const uint8_t> rom, megamix::Venue event=megamix::Venue::Nitro) {
    using megamix::Venue;
    using namespace megamix::revenge;
    auto source=[&](unsigned id) {
        auto b=localFile(rom,id);
        if (b.size()!=2096 || u32(b,0)!=0x54455800 || u32(b,4)!=0x00800020 ||
            u32(b,8)!=0x04020010) throw std::runtime_error("Unsupported Arena label");
        return b;
    };
    const auto sd=source(0x462d),raw=source(0x462b),king=source(0x462e),wm=source(0x4632);
    Blob out=sd;
    std::fill(out.begin()+48,out.end(),0);
    unsigned dest=16;
    auto glyph=[&](const Blob& b,unsigned left,unsigned width) {
        for (unsigned y=0;y<32;y++) for (unsigned x=0;x<width;x++) {
            const auto i=left+x;
            const auto c=(b[48+y*64+i/2]>>(i%2?0:4))&15;
            out[48+y*64+(dest+x)/2]|=c<<((dest+x)%2?0:4);
        }
        dest+=width+1;
    };
    if (event==Venue::Starrcade) {
        glyph(sd,10,10); glyph(wm,45,9); glyph(sd,33,10);
        glyph(raw,17,10); glyph(raw,17,10); glyph(sd,43,10);
        glyph(sd,33,10); glyph(sd,64,10); glyph(wm,60,7);
        return out;
    }
    if (event==Venue::SouledOut) {
        const auto surv=source(0x4630);
        dest=18;
        glyph(sd,10,10); glyph(sd,74,10); glyph(surv,10,9);
        glyph(wm,54,6); glyph(wm,60,7); glyph(sd,64,10);
        dest+=4;
        glyph(sd,74,10); glyph(surv,10,9); glyph(wm,45,9);
        return out;
    }
    if (event==Venue::Havoc || event==Venue::Bash || event==Venue::SuperBrawl) {
        // Borrow the H from BACKLASH, the L and E from WRESTLEMANIA
        // and the V from SURVIVOR SERIES. Set a full single line, then
        // fit it to the wider stock labels with area-filtered coverage.
        const auto back=source(0x4633),surv=source(0x4630);
        std::array<std::array<unsigned,192>,32> line{};
        unsigned pen=0;
        auto letter=[&](const Blob& b,unsigned left,unsigned width) {
            for (unsigned y=7;y<=23;y++) for (unsigned i=0;i<width;i++) {
                unsigned x=left+i;
                line[y][pen+i]=(b[48+64*y+x/2]>>(x%2?0:4))&15;
            }
            pen+=width+1;
        };
        if (event==Venue::SuperBrawl) {
            letter(sd,10,10); letter(surv,10,9);
            // The P shares the bowl and stem of the stock R.
            const unsigned stem=pen;
            letter(raw,17,10);
            for (unsigned y=16;y<=23;y++) for (unsigned i=4;i<10;i++) line[y][stem+i]=0;
            letter(wm,60,7); letter(raw,17,10); letter(back,22,10);
            letter(raw,17,10); letter(sd,33,10); letter(sd,85,15); letter(wm,54,6);
            pen+=3;
            letter(surv,41,9);
            for (int i=0;i<3;i++) letter(king,13,4);
        } else if (event==Venue::Bash) {
            letter(back,22,10); letter(sd,33,10); letter(sd,10,10); letter(back,91,10);
            pen+=3;
            letter(sd,33,10); letter(wm,45,9);
            pen+=3;
            letter(wm,45,9); letter(back,91,10); letter(wm,60,7);
            pen+=3;
            letter(back,22,10); letter(wm,60,7); letter(sd,33,10); letter(sd,43,10); letter(back,91,10);
        } else {
            letter(back,91,10); letter(sd,33,10);
            letter(wm,54,6); letter(wm,54,6);
            letter(sd,74,10); letter(sd,85,15);
            letter(wm,60,7); letter(wm,60,7); letter(sd,100,10);
            pen+=3;
            letter(back,91,10); letter(sd,33,10);
            letter(surv,41,9); letter(sd,74,10); letter(sd,43,10);
        }
        --pen;
        constexpr unsigned width=118;
        for (unsigned y=7;y<=23;y++) for (unsigned x=0;x<width;x++) {
            unsigned sum=0;
            for (unsigned k=0;k<pen;k++) sum+=line[y][(x*pen+k)/width];
            const unsigned p=x+(128-width)/2;
            out[48+y*64+p/2]|=((sum+pen/2)/pen)<<(p%2?0:4);
        }
        return out;
    }
    glyph(sd,85,15); glyph(sd,43,10); glyph(sd,85,15);
    dest+=3;
    glyph(sd,100,10); glyph(king,13,4); glyph(wm,45,9); glyph(raw,17,10); glyph(sd,74,10);
    return out;
}

// Build the brand badges and optional capacity test labels in the cartridge's Arena texture format.
// Lettering and palette come from the installed labels. Each number gets
// its own cache key so the game can hold all ten visible rows at once.
void menuArt(Files& target, std::span<const uint8_t> rom) {
    using namespace megamix::venue;
    const auto base=menuLabel(rom);
    auto blank=[&](unsigned width=128) {
        Blob b=base;
        b.resize(48+width*16);
        b[5]=width;
        std::fill(b.begin()+48,b.end(),0);
        return b;
    };
    auto point=[](Blob& b,unsigned x,unsigned y,unsigned c) {
        auto& v=b.at(48+y*(b[5]/2)+x/2);
        const unsigned shift=(x&1)?0:4;
        v=uint8_t((v&~(15u<<shift))|(c<<shift));
    };
    auto copyGlyph=[&](Blob& b,unsigned at,unsigned from,unsigned w) {
        for (unsigned y=0;y<32;++y) for (unsigned i=0;i<w;++i) {
            const unsigned x=from+i;
            point(b,at+i,y,(base[48+y*64+x/2]>>((x&1)?0:4))&15);
        }
    };
    // Nine-by-fifteen figures, aligned with the 15-pixel Arena caps.
    constexpr uint8_t digits[][9]={
        {14,27,27,27,27,27,27,27,14},{4,12,28,12,12,12,12,12,30},
        {14,27,3,3,6,12,24,24,31},{14,27,3,3,14,3,3,27,14},
        {2,6,14,22,22,22,31,6,6},{31,24,24,30,3,3,3,27,14},
        {14,27,24,24,30,27,27,27,14},{31,3,3,6,6,12,12,12,12},
        {14,27,27,27,14,27,27,27,14},{14,27,27,27,15,3,3,27,14}
    };
    if constexpr (count==reserved) for (unsigned n=1;n<=count;++n) {
        Blob b=blank();
        copyGlyph(b,4,16,98);
        for (unsigned j=0;j<2;++j) {
            const auto& bits=digits[j ? n%10 : n/10];
            for (unsigned y=0;y<15;++y) for (unsigned x=0;x<9;++x)
                if (bits[y*9/15] & (16u>>(x*5/9))) point(b,104+j*10+x,8+y,15);
        }
        file(target,numbered+n-1)=std::move(b);
    }
    for (unsigned wcw=0;wcw<2;++wcw) {
        auto b=blank();
        copyGlyph(b,42,16,15);
        copyGlyph(b,58,wcw ? 32 : 16,wcw ? 10 : 15);
        if (wcw) copyGlyph(b,69,16,15);
        else {
            // The top two strokes of E with the same stem as I.
            copyGlyph(b,75,73,4);
            for (unsigned x=75;x<84;++x) for (unsigned y=8;y<18;++y)
                if (y<=10 || (y>=14 && y<=16 && x<83)) point(b,x,y,15);
        }
        b[20]=0xfe; b[21]=0x41;
        for (int y=-11;y<=11;++y) for (int x=-11;x<=11;++x) {
            if (x*x+y*y>121) continue;
            const auto c=(x>=-5 && x<=4 && std::abs(y)<=((x+6)*2/3)) ? 1u : 2u;
            point(b,22+x,15+y,c);
            point(b,105-x,15+y,c);
        }
        file(target,brand+wcw)=std::move(b);
        auto bar=blank(16);
        for (unsigned y=0;y<32;++y) for (unsigned x=0;x<16;++x)
            point(bar,x,y, wcw ? (x<4 ? 15 : 11) : (x<3 || x>12 ? 6 : 2));
        file(target,track+wcw)=std::move(bar);
    }
    file(target,havocLabel)=menuLabel(rom,megamix::Venue::Havoc);
    file(target,superLabel)=menuLabel(rom,megamix::Venue::SuperBrawl);
    file(target,starLabel)=menuLabel(rom,megamix::Venue::Starrcade);
    file(target,bashLabel)=menuLabel(rom,megamix::Venue::Bash);
    file(target,souledLabel)=menuLabel(rom,megamix::Venue::SouledOut);
    file(target,label)=base;
}

// The native preview is six 64x32 CI8 tiles in column-major order.
// Compose a front elevation from Nitro's own set materials. Each source
// palette gets a separate bank so the truss and the illuminated signs
// retain their original colours.
#include "havoc.inc"
#include "souled.inc"
#include "bash.inc"
#include "starrcade.inc"
#include "superbrawl.inc"

void makePreview(Files& target, megamix::Venue event=megamix::Venue::Nitro) {
    using megamix::Venue;
    using namespace megamix::venue;
    unsigned firstTile=preview;
    uint16_t (*materialFile)(unsigned)=vfile;
    switch (event) {
        case Venue::SuperBrawl: firstTile=superPreview; materialFile=brawlArt; break;
        case Venue::Starrcade: firstTile=starPreview; materialFile=starArt; break;
        case Venue::Bash:      firstTile=bashPreview;   materialFile=beachArt; break;
        case Venue::SouledOut: firstTile=souledPreview; materialFile=jart; break;
        case Venue::Havoc:     firstTile=havocPreview;  materialFile=art; break;
        case Venue::Nitro:     break;
        default: throw std::runtime_error("Unknown WCW preview");
    }
    std::array<uint8_t,128*96> scene{};
    Blob tile(2576,0);
    const uint8_t header[]={'T','E','X',0,0,64,0,32,8,2,1,0};
    std::copy_n(header,sizeof(header),tile.begin());
    tile[17]=1;
    unsigned bank=0;
    auto draw=[&](unsigned material,int x,int y,int w,int h,bool mirror=false) {
        bank+=16;
        auto& pal=file(target,materialFile(material));
        auto& tex=file(target,materialFile(material+1));
        std::copy(pal.begin(),pal.end(),tile.begin()+16+2*bank);
        for (int v=0;v<h;v++) for (int u=0;u<w;u++) {
            if (unsigned(x+u)>=128 || unsigned(y+v)>=96) continue;
            auto c=ci4(tex,(mirror?w-u-1:u)*(tex[0]+1)/w,v*(tex[1]+1)/h);
            if (pal[c*2+1]&1) scene[(y+v)*128+x+u]=bank+c;
        }
    };
    if (event==Venue::SuperBrawl) {
        draw(0x38d,37,23,54,65);
        draw(0x38b,0,42,30,16); draw(0x38b,98,42,30,16);
        draw(0x38b,26,8,76,19);
        draw(0x38f,0,81,128,15);
    } else if (event==Venue::Starrcade) {
        draw(0x3d6,0,6,64,33,true); draw(0x3d6,64,6,64,33);
        draw(0x3d2,0,31,34,51); draw(0x3d2,94,31,34,51,true);
        draw(0x3d0,34,24,60,63);
        draw(0x3d4,21,53,16,18); draw(0x3d4,91,53,16,18);
    } else if (event==Venue::Bash) {
        draw(0x3c2,0,0,128,64);
        draw(0x3bc,0,63,128,64);
        draw(0x3be,0,17,43,47);
        draw(0x3be,85,17,43,47,true);
        draw(0x3c0,32,4,64,62);
        draw(0x3b8,3,32,38,50);
    } else if (event==Venue::SouledOut) {
        draw(0x35e,0,58,128,38);
        draw(0x358,34,4,60,56);
        draw(0x35a,4,14,29,33); draw(0x35a,95,14,29,33);
        draw(0x350,8,63,112,28);
    } else if (event==Venue::Havoc) {
        draw(0x3a4,0,60,128,36);
        for (int x:{0,89}) {
            draw(0x3a2,x,7,39,23);
            draw(0x3a0,x,30,39,32);
            draw(0x3a8,x-5,46,48,23);
        }
        draw(0x39c,42,6,44,59);
        draw(0x3a6,31,5,15,15);
        draw(0x39e,21,66,86,28);
    } else {
        draw(0x315,0,58,128,38);
        draw(0x371,8,7,18,36); draw(0x371,102,7,18,36);
        draw(0x36d,30,14,26,56); draw(0x36d,72,14,26,56,true);
        draw(0x36f,28,18,8,44); draw(0x36f,92,18,8,44);
        draw(0x373,-8,34,38,36); draw(0x375,98,34,38,36);
        draw(0x36b,49,2,30,30);
        draw(0x36b,80,50,46,46);
    }
    for (unsigned n=0;n<6;n++) {
        for (unsigned v=0;v<32;v++)
            std::copy_n(scene.begin()+(v+n%3*32)*128+n/3*64,64,tile.begin()+528+v*64);
        file(target,firstTile+n)=tile;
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
    makePreview(target);
    loadHavoc(target,rom);
    makePreview(target,megamix::Venue::Havoc);
    loadSouled(target,rom);
    makePreview(target,megamix::Venue::SouledOut);
    loadBash(target,rom);
    makePreview(target,megamix::Venue::Bash);
    loadBrawl(target,rom);
    makePreview(target,megamix::Venue::SuperBrawl);
    loadStarrcade(target,rom);
    makePreview(target,megamix::Venue::Starrcade);
    fitFloor(target);
    loadCloseup(target,rom);
    fitRingside(target, convertModel(rom, 0x2f5, false));
    auto adapt = [&](unsigned dest, unsigned source, unsigned w, unsigned h) {
        file(target, dest) = file(target, vfile(source));
        file(target, dest+1) = resize(file(target, vfile(source+1)), w, h);
    };
    adapt(post, 0x2ee, 32, 128);
    adapt(postLink, 0x2f1, 64, 64);
    adapt(pad, 0x379, 64, 32);
    adapt(rail, 0x30b, 128, 32);
    // Revenge's own 64x64 event graphic has a brighter palette
    // than the sign baked for the arena. Use it for the native strips.
    const auto events = megamix::revenge::file(rom,0x3f);
    const auto mark = member(events,18,21);
    if (mark.size()!=2096 || megamix::revenge::u32(mark,0)!=0x54455800 ||
        megamix::revenge::u32(mark,4)!=0x00400040 || megamix::revenge::u32(mark,8)!=0x04020010)
        throw std::runtime_error("Unexpected Nitro emblem dimensions");
    file(target,badge)={mark.begin(),mark.end()};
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
        loadBroadcast();
        files = std::move(next);
        ready = true;
        std::fprintf(stderr, "[Nitro] Installed Nitro, Halloween Havoc, Souled Out, Bash at the Beach, Starrcade and SuperBrawl VIII from NW2E.\n");
    } catch (const std::exception& e) {
        std::fprintf(stderr,"[Nitro] %s\n",e.what());
    }
    return ready;
}
bool nitroReady() { return ready; }
bool initNitroLocal(std::span<const uint8_t> rom) {
    if (!ready) return false;
    auto& label=file(files,venue::label);
    if (!label.empty()) return true;
    try {
        auto rails=closeRails(rom);
        menuArt(files,rom);
        file(files,walkRails)=std::move(rails);
        return true;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"[Nitro] %s\n",e.what());
        return false;
    }
}
}

// The distant Survivor Series screen uses a mirrored half image twice
// per row. Give the two existing pieces a continuous U axis. Repack the
// original CI4 fallback to match that axis when no wrestler is on stage.
// The local stage uses different animated assets and already has full UVs.
void megamix::initSurvivorScreen(std::span<const uint8_t> rom) {
    if (!survivorParts[0].empty()) return;
    std::array<Blob,6> parts;
    for (unsigned row=0;row<2;++row) {
        auto& mesh=parts[row];
        mesh=reels::localFile(rom,0x5be + row);
        if (mesh.size()<68 || mesh[1]!=6 || mesh[2]!=4) return;
        for (unsigned n=8;n<56;n+=8)
            mesh[n+3]=mesh[n]==53 ? 0 : mesh[n]==0 ? 32 : 63;
        parts[2+row*2]=reels::localFile(rom,0x89b+row*2);
        auto& tile=parts[3+row*2];
        tile=reels::localFile(rom,0x89c+row*2);
        if (tile.size()!=2056) return;
        const auto halfTile=tile;
        for (unsigned y=8;y<tile.size();y+=32) {
            for (unsigned x=0;x<32;++x) {
                unsigned a=x<16?x*2:63-x*2;
                tile[y+x]=(halfTile[y+a]&0xf0) | (halfTile[y+(a^1)]>>4);
            }
        }
    }
    survivorParts=std::move(parts);
}

extern "C" int nm_nitro_file(uint8_t* ram, uint32_t desc, uint32_t id, uint32_t dest) {
    const bool display=id>=survivor && id<survivor+survivorParts.size();
    if ((!ready && !display) || id < first || id >= first + files.size()) return 0;
    if (!display && !megamix::isNitro() &&
        (id==badge || !megamix::venue::menuImage(id))) return 0;
    const auto& source = display ? survivorParts[id-survivor] : files[id-first];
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
    if (models==0x8005051c && palettes==0x80050534 && count==11 &&
        !survivorParts[0].empty() && half(ram,0x800457a4)==0x2a && !megamix::isNitro()) {
        constexpr unsigned copyList=heap+0x2400;
        for (unsigned i=0;i<count;++i) {
            const bool panel=i==6 || i==7;
            putHalf(ram,copyList+2*i,panel?survivor+i-6:half(ram,models+2*i));
            putHalf(ram,copyList+0x100+2*i,panel?survivor+2+2*(i-6):half(ram,palettes+2*i));
        }
        return copyList;
    }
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
            // The entrance overlay shares the stage list but has no active
            // fight in room 10. Only a match takes the sloping exit.
            const bool fighting=word(ram,0x80159628)==10;
            if (megamix::isSuperBrawl() || megamix::isStarrcade() || megamix::isBash() || megamix::isHavoc() || megamix::isSouledOut()) {
                closeup=megamix::isSuperBrawl() ? closeBrawl : megamix::isStarrcade() ? closeStar : megamix::isBash() ? closeBash : megamix::isHavoc() ? closeHavoc : closeSouled;
                if (fighting) {
                    if (megamix::isBash()) closeup[0].model=matchFloor;
                    closeup[1].model=returnRamp;
                }
                if (fighting || file(files,walkRails).empty())
                    for (auto& p:closeup) if (p.model==walkRails) p={vfile(0x2f4),0};
            } else stageList(closeup,fighting);
            return custom(6,closeup);
        }
        if ((models == 0x800509c8 && palettes == 0x800509e4 && count == 13) ||
            ((models == 0x80050a08 || models == 0x80050a0c) && count == 1))
            return custom(7,std::span(closeup).first(count));
    }
    if (half(ram,0x8007d798) != 0) return 0;
    if (megamix::isSuperBrawl()) {
        if (models==0x80050370 && palettes==0x8005038c) return custom(0,distantBrawl);
        if (models==0x80050040 && palettes==0x80050048) return custom(1,brawlMat);
        if (models==0x80050064 && palettes==0x8005006c) return custom(4,souledOutside);
        if (models==0x800507b4) {
            auto sides=std::to_array(skirts);
            for (auto& p:sides) if (p.palette) p.palette=brawlArt(0x38f);
            return custom(2,sides);
        }
    }
    if (megamix::isStarrcade()) {
        if (models==0x80050370 && palettes==0x8005038c) return custom(0,distantStar);
        if (models==0x80050040 && palettes==0x80050048) return custom(1,starMat);
        if (models==0x80050064 && palettes==0x8005006c) return custom(4,souledOutside);
        if (models==0x800507b4) {
            auto sides=std::to_array(skirts);
            for (auto& p:sides) if (p.palette) p.palette=jart(0x35e);
            sides[1]={vfile(0x2f7),starArt(0x3d8)};
            return custom(2,sides);
        }
    }
    if (megamix::isBash()) {
        if (models==0x80050370 && palettes==0x8005038c) return custom(0,distantBash);
        if (models==0x80050040 && palettes==0x80050048) return custom(1,beachMat);
        if (models==0x80050064 && palettes==0x8005006c) return custom(4,souledOutside);
        if (models==0x800507b4) {
            auto sides=std::to_array(skirts);
            for (auto& p:sides) if (p.palette) p.palette=jart(0x35e);
            sides[1]={vfile(0x2f7),beachArt(0x3c4)};
            return custom(2,sides);
        }
    }
    if (megamix::isSouledOut()) {
        if (models==0x80050370 && palettes==0x8005038c) return custom(0,distantSouled);
        if (models==0x80050040 && palettes==0x80050048) return custom(1,souledMat);
        if (models==0x80050064 && palettes==0x8005006c) return custom(4,souledOutside);
        if (models==0x800507b4) {
            auto sides=std::to_array(skirts);
            for (auto& p:sides) if (p.palette) p.palette=jart(0x35e);
            sides[1]={vfile(0x2f7),jart(0x35a)};
            return custom(2,sides);
        }
    }
    if (megamix::isHavoc()) {
        if (models==0x80050370 && palettes==0x8005038c) return custom(0,distantHavoc);
        if (models==0x80050040 && palettes==0x80050048) return custom(1,havocMat);
        if (models==0x80050064 && palettes==0x8005006c) return custom(4,havocOutside);
        if (models==0x800507b4) {
            auto sides=std::to_array(skirts);
            for (auto& p:sides) if (p.palette) p.palette=art(0x3ae);
            sides[1]={vfile(0x2f7),art(0x3aa)};
            return custom(2,sides);
        }
    }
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
        case 0x7f9: return megamix::isSuperBrawl() ? brawlPad : megamix::isStarrcade() ? starPad : megamix::isBash() ? beachPad : megamix::isSouledOut() ? januaryPad : megamix::isHavoc() ? shroud : pad;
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
// DF42C is the native VS background cache. Each 64x30 tile is
// addressed independently. Only tile zero carries the 16-colour TLUT.
extern "C" uint32_t nm_stage_tile(uint8_t* ram,unsigned id,unsigned tile) {
    // After confirmation AKI continues drawing the same VS tiles as
    // the next screen loads. Keep the venue until the last fade frame.
    const unsigned screen=half(ram,0x800457a4);
    if (!ready || tile>=40 || id!=0x468d+tile || (screen!=0x19 && screen!=0x2a && screen!=0x28) ||
        !megamix::isNitro()) return 0;
    const auto& bytes=broadcast[eventIndex()].stage;
    if (bytes.empty()) return 0;
    const unsigned offset=tile ? 32+tile*960 : 0;
    const auto block=std::span(bytes).subspan(offset,tile ? 960 : 992);
    copy(ram,picture+offset,block);
    return picture+offset;
}

extern "C" uint32_t nm_plate_layout(uint8_t* ram,unsigned original) {
    if (!ready || original!=0x80125280 || !megamix::isNitro() ||
        half(ram,original)!=0x4674) return original;
    unsigned event=eventIndex();
    const auto& plate=broadcast[event].label;
    if (plate.empty()) return original;
    copy(ram,panels,plate);
    // Native 18-byte source/destination rectangles. The final null
    // record anchors the game's dynamic name, outline and fade.
    unsigned row=layout;
    for (unsigned i=0;i<panelCount;i++,row+=18) {
        constexpr unsigned width=68;
        const int values[]{0x4673,0,0,64,64,int(width*i)-136,-32,int(width),48};
        for (unsigned j=0;j<std::size(values);j++) putHalf(ram,row+2*j,uint16_t(values[j]));
    }
    for (unsigned i=0;i<18;i+=2) putHalf(ram,row+i,0);
    // The Rev 1 name drawer centres up to 240 units of type on a
    // 480-unit horizontal grid. Leave the left logo clear at full width.
    constexpr unsigned center[]{280,300,303,280,292,240};
    constexpr unsigned baseline[]{192,189,194,187,187,187};
    static_assert(std::size(center)==std::size(broadcast) && std::size(baseline)==std::size(broadcast));
    putHalf(ram,row+10,center[event]);
    putHalf(ram,row+12,baseline[event]);
    return layout;
}

extern "C" uint32_t nm_nitro_badge(uint8_t* ram, uint32_t row, uint32_t original) {
    if (ready && row-layout<panelCount*18 && (row-layout)%18==0 && megamix::isNitro() &&
        !broadcast[eventIndex()].label.empty()) return panels+(row-layout)/18*panelBytes;
    // Only redirect the single event logo draw. Native texture references,
    // dynamic plate layout and the original artwork stay owned by the HUD.
    if (!ready || !megamix::isNitro() || row != 0x801252b6 || half(ram,row) != 0x4673)
        return original;
    constexpr uint32_t address = heap + 0x1000;
    copy(ram,address,file(files,megamix::isSuperBrawl() ? megamix::venue::superBadge : megamix::isStarrcade() ? megamix::venue::starBadge : megamix::isBash() ? megamix::venue::bashBadge : megamix::isSouledOut() ? megamix::venue::souledBadge : megamix::isHavoc() ? megamix::venue::havocBadge : badge));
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
