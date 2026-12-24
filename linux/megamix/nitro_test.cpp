// Standalone, with a private, synthetic guest. Supply a canonical NW2E image.
#include "nitro.h"
#include "venue.h"
#include <set>
#include "registry.h"
#include "revenge_files.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>

extern "C" {
int nm_nitro_file(uint8_t*, uint32_t, uint32_t, uint32_t);
uint32_t nm_nitro_list(uint8_t*, uint32_t, uint32_t, uint32_t);
uint32_t nm_nitro_material(uint8_t*,uint32_t,uint32_t);
uint32_t nm_stage_tile(uint8_t*,uint32_t,uint32_t);
uint32_t nm_plate_layout(uint8_t*,uint32_t);
uint32_t nm_nitro_badge(uint8_t*,uint32_t,uint32_t);
uint32_t nm_nitro_emitter_height(uint32_t, uint32_t);
uint32_t nm_nitro_lighting(const uint8_t*, uint32_t);
void nm_nitro_ropes(uint8_t*,uint32_t,uint32_t);
}
static bool active, october;
static bool january=false;
static bool july=false;
static bool december=false;
static bool february=false;
bool megamix::isSuperBrawl(){return february;}
bool megamix::isStarrcade(){return december;}
bool megamix::isBash(){return july;}
bool megamix::isSouledOut(){return january;}
bool megamix::isHavoc(){return active && october;}
bool megamix::isNitro() { return active; }
bool megamix::isDdp(unsigned player) { return player == 1; }

static uint8_t ram[0x800000];
template<class T> static T readGuest(uint32_t p) {
    T t;
    std::memcpy(&t,ram + ((p&0x7fffff)^(4-sizeof(T))),sizeof(T));
    return t;
}
template<class T> static void writeGuest(uint32_t p, T t) {
    std::memcpy(ram + ((p&0x7fffff)^(4-sizeof(T))),&t,sizeof(T));
}
static void checkBytes(uint32_t p, std::span<const uint8_t> data) {
    for (auto b : data) assert(readGuest<uint8_t>(p++) == b);
}

// When the private artwork is available, check every tile and the
// native name anchor. Source-only builds must retain the factory fallback.
static void checkBroadcast() {
    using namespace megamix::venue;
    constexpr unsigned original=0x80125280;
    writeGuest<uint16_t>(original,0x4674);
    writeGuest<uint16_t>(0x800457a4,0x19);
    assert(nm_plate_layout(ram,original)==original && !nm_stage_tile(ram,0x468d,0));
    std::set<std::vector<uint8_t>> scenes, bars;
    for (unsigned e=0;e<eventCount;e++) {
        active=true; october=e==1; january=e==2; july=e==3; december=e==4; february=e==5;
        std::string root=std::string("assets/megamix/broadcast/")+events[e].slug;
        auto read=[&](const char* ext) {
            std::ifstream in(root+ext,std::ios::binary);
            return std::vector<uint8_t>(std::istreambuf_iterator<char>(in),{});
        };
        auto plate=read(".plate"), shot=read(".stage");
        const unsigned layout=nm_plate_layout(ram,original);
        assert(nm_plate_layout(ram,original+18)==original+18);
        assert(!nm_stage_tile(ram,0x468c,0) && !nm_stage_tile(ram,0x468e,0));
        assert(!nm_stage_tile(ram,0x468d+40,40));
        if (plate.empty()) assert(layout==original);
        else {
            assert(plate.size()==8384 && bars.insert(plate).second && layout!=original);
            for (unsigned j=0;j<4;j++) {
                const unsigned row=layout+18*j;
                assert(readGuest<uint16_t>(row)==0x4673);
                const unsigned img=nm_nitro_badge(ram,row,0);
                assert(img && readGuest<uint32_t>(img)==0x54455800);
                checkBytes(img,std::span(plate).subspan(j*2096,2096));
            }
            const unsigned center=readGuest<uint16_t>(layout+82);
            constexpr unsigned left[]{120,168,174,144,147,40};
            constexpr unsigned right[]{440,434,436,414,432,440};
            assert(!readGuest<uint16_t>(layout+72));
            assert(center>=left[e]+120 && center+120<=right[e]);
            assert(nm_nitro_badge(ram,layout+72,99)==99);
        }
        if (shot.empty()) assert(!nm_stage_tile(ram,0x468d,0));
        else {
            assert(shot.size()==38432 && scenes.insert(shot).second);
            for (unsigned sc : {0x19,0x2a,0x28}) for (unsigned t=0;t<40;t++) {
                writeGuest<uint16_t>(0x800457a4,sc);
                unsigned ptr=nm_stage_tile(ram,0x468d+t,t);
                assert(ptr);
                checkBytes(ptr,std::span(shot).subspan(t?32+960*t:0,t?960:992));
            }
        }
        writeGuest<uint16_t>(0x800457a4,0x1b);
        assert(!nm_stage_tile(ram,0x468d,0));
        writeGuest<uint16_t>(0x800457a4,0x19);
    }
    writeGuest<uint16_t>(0x800457a4,0);
    active=october=january=july=december=february=false;
    std::printf("Verified %zu native plates and %zu matchup stages.\n",bars.size(),scenes.size());
}

int main(int argc, char** argv) {
    assert(argc == 2 || argc == 3);
    std::ifstream in(argv[1],std::ios::binary);
    std::vector<uint8_t> rom(0x1000000);
    assert(in.read(reinterpret_cast<char*>(rom.data()),rom.size()));
    assert(!megamix::initNitro({}));
    rom[0x374b6] ^= 1;
    assert(!megamix::initNitro(rom) && !megamix::nitroReady());
    rom[0x374b6] ^= 1;
    assert(megamix::initNitro(rom) && megamix::nitroReady());
    if (argc==3) {
        std::ifstream in(argv[2],std::ios::binary);
        std::vector<uint8_t> game(0x2000000);
        assert(in.read(reinterpret_cast<char*>(game.data()),game.size()));
        assert(megamix::initNitroLocal(game));
    }
    checkBroadcast();
    auto stage = []{ return nm_nitro_list(ram,0x80050370,0x8005038c,13); };
    assert(!stage() && !nm_nitro_material(ram,0x7f8,0x7f7));
    active = true;
    writeGuest<uint16_t>(0x8007d798,2);
    assert(!stage() && !nm_nitro_material(ram,0x7f8,0x7f7));
    writeGuest<uint16_t>(0x8007d798,0);
    assert(!nm_nitro_list(ram,0x80050370,0x8005038c,12));
    assert(nm_nitro_material(ram,0x7f8,0x7f7) == 0x70f2);
    constexpr uint32_t desc = 0x801ffff0, dest = 0x80200000;
    assert(!nm_nitro_file(ram,desc,0x576,dest));
    assert(!nm_nitro_file(ram,desc,0x7080,0x807ffff8));
    auto base = stage();
    assert(base == 0x807a0000);
    for (unsigned i=0; i<10; ++i) {
        auto model = readGuest<uint16_t>(base+2*i);
        assert(model == 0x7000 + megamix::revenge::u16(rom,0x374b6+2*i) - 0x2e0);
        assert(nm_nitro_file(ram,desc,model,0));
        auto size = readGuest<uint32_t>(desc+8);
        assert(nm_nitro_file(ram,desc,model,dest));
        assert(readGuest<uint8_t>(dest) == 9 && readGuest<uint8_t>(dest+7) == 0);
        assert(size == 8u+8u*readGuest<uint8_t>(dest+1)+3u*readGuest<uint8_t>(dest+2));
    }
    auto closeup = nm_nitro_list(ram,0x800508a0,0x80050934,73);
    assert(closeup && closeup != base);
    assert(readGuest<uint16_t>(closeup+144) == 0x7014);
    assert(readGuest<uint16_t>(closeup+0x100+144) == 0);
    auto key = readGuest<uint16_t>(base+0x100+18);
    assert(key == 0x708b);
    writeGuest<uint32_t>(0x8008400c,dest);
    nm_nitro_ropes(ram,dest,0);
    for (unsigned i=0; i<84; ++i)
        assert(readGuest<uint32_t>(dest+16*i+12) == (rom[0x37924+i%4]*0x01010100u | 255));
    writeGuest<uint16_t>(0x801252b6,0x4673);
    auto badge = nm_nitro_badge(ram,0x801252b6,dest);
    assert(badge != dest && readGuest<uint32_t>(badge) == 0x54455800);
    auto original = megamix::revenge::file(rom,0x36c);
    auto palette = megamix::revenge::file(rom,0x36b);
    auto signs = megamix::revenge::file(rom,0x3f);
    checkBytes(badge,std::span(signs).subspan(megamix::revenge::u32(signs,4+18*4),2096));
    assert(nm_nitro_badge(ram,0x80125280,dest) == dest);

    // The distant sign retains the original palette. The retired
    // movie keys are inaccessible, even while a Nitro card is active.
    assert(nm_nitro_file(ram, desc, key, dest));
    checkBytes(dest, palette);
    assert(nm_nitro_file(ram, desc, key+1, dest));
    checkBytes(dest+8, std::span(original).subspan(8));
    assert(!nm_nitro_file(ram, desc, 0x70e8, dest));
    assert(!nm_nitro_file(ram, desc, 0x70e9, dest));

    // The walkout and fight share the real close-up geometry. Inspect
    // both vertex cache restarts and each material pair through the loader.
    constexpr uint32_t other=dest+0x1000;
    auto part = [&](unsigned i){return readGuest<uint16_t>(closeup+i*2);};
    assert(part(0)==0x70da && part(1)==0x70dc);
    if (argc==3) assert(part(34)==0x70dd && readGuest<uint16_t>(closeup+0x100+68)==0x70e6);
    for (unsigned i=0; i<(argc==3 ? 35u : 34u); ++i) {
        if (i>=2 && i<33) assert(part(i)==0x70a0+i-2);
        assert(nm_nitro_file(ram,desc,part(i),dest));
        const auto nv=readGuest<uint8_t>(dest+1), nf=readGuest<uint8_t>(dest+2);
        assert(nv && nv<=32 && nf && nf<=40);
        assert(readGuest<uint32_t>(desc+8)==8+8u*nv+3u*nf);
        for (unsigned j=0; j<3u*nf; j++) assert(readGuest<uint8_t>(dest+8+8*nv+j)<nv);
        unsigned palette=readGuest<uint16_t>(closeup+0x100+2*i);
        assert(nm_nitro_file(ram,desc,palette,other) && readGuest<uint32_t>(desc+8)==32);
        assert(nm_nitro_file(ram,desc,palette+1,other));
        assert(readGuest<uint32_t>(desc+8)==8u+(readGuest<uint8_t>(other)+1u)*(readGuest<uint8_t>(other+1)+1u)/2);
        for (unsigned j=0; j<nv; j++) {
            auto at=[&](unsigned axis) {
                return (1+readGuest<uint8_t>(dest))*(16*readGuest<int8_t>(dest+4+axis)+
                                                      readGuest<int8_t>(dest+8+8*j+axis));
            };
            if (i==34) {
                assert(nv==20 && nf==16 && (at(1)==0 || at(1)==90));
                int z=at(2)+megamix::nitroStageOffset;
                assert(z==880 || z==1450 || z==2020);
            }
            if (i==2) assert(at(1)==0 && (at(2)==-680 || at(2)==220));
            if (i==21 || i==22) {
                assert(std::abs(at(0))>=178 && std::abs(at(0))<640 && at(2)>=-122);
                assert(at(1)==0 || at(1)==90);
            }
        }
    }
    writeGuest<uint32_t>(0x80159628,10);
    assert(nm_nitro_list(ram,0x800508a0,0x80050934,73)==closeup);
    assert(part(34)==0x7014);
    assert(part(0)==0x70db && part(1)==0x70df && part(2)==0x7014);
    for (unsigned i=3;i<33;i++) assert(part(i)==0x70a0+i-2);
    assert(nm_nitro_file(ram,desc,part(1),dest));
    assert(readGuest<int8_t>(dest+9)==0 && readGuest<int8_t>(dest+10)==-54);
    assert(readGuest<int8_t>(dest+17)==-20 && readGuest<int8_t>(dest+18)==-104);
    writeGuest<uint32_t>(0x80159628,0);

    // Retain the distant set's floor, static sign and towers at ringside.
    {
        const auto list=base;
        constexpr int root = 1500;
        constexpr int portal = 2490;
        for (unsigned part : {2, 3, 4, 9, 10, 11}) {
            auto model = readGuest<uint16_t>(list + part*2);
            assert(nm_nitro_file(ram, desc, model, dest));
            const auto n = readGuest<uint8_t>(dest+1);
            assert(n && 8 + 8*n + 3u*readGuest<uint8_t>(dest+2) == readGuest<uint32_t>(desc+8));
            for (unsigned k = 8+8*n; k < readGuest<uint32_t>(desc+8); ++k)
                assert(readGuest<uint8_t>(dest+k) < n);
            int minX = 9999, minY = 9999, minZ = 9999, maxX = -9999, maxY = -9999, maxZ = -9999;
            for (unsigned j = 0; j < n; ++j) {
                auto at = [j](unsigned axis) {
                    return 160*readGuest<int8_t>(dest+4+axis) + 10*readGuest<int8_t>(dest+8+8*j+axis);
                };
                minX=std::min(minX,at(0)); maxX=std::max(maxX,at(0));
                minY=std::min(minY,at(1)); maxY=std::max(maxY,at(1));
                minZ=std::min(minZ,root+at(2)); maxZ=std::max(maxZ,root+at(2));
            }
            if (part == 3 || part == 4) {
                assert(minZ == portal && maxZ == portal && minY == 0 && maxY == 360);
                assert(part == 3 ? minX == 50 : maxX == -50);
            } else if (part == 9) {
                assert(minX == -80 && maxX == 80 && minY == 260 && maxY == 420);
                assert(minZ == portal - 10 && maxZ == minZ);
            } else {
                assert(minY == 0 && maxY == 0);
                assert(minX == (part == 11 ? -500 : -150) && maxX == -minX);
                if (part == 10) {
                    assert(minZ == portal - 1960);
                    assert(maxZ == portal - 470);
                } else {
                    assert(minZ == portal - 470 && maxZ == portal + 270);
                }
            }
        }
    }
    assert(nm_nitro_lighting(ram, 0x101) == 0x101);
    writeGuest<uint32_t>(0x80133b94, 1);
    assert(nm_nitro_lighting(ram, 0x101) == 1);
    assert(nm_nitro_lighting(ram, 0xa7b2) == 0xa0b2);
    for (uint32_t i=0; i<5; ++i) assert(nm_nitro_emitter_height(0x80131dac + 8*i, 160) == 0);
    assert(nm_nitro_emitter_height(0x80131dac + 40, 160) == 160);
    assert(nm_nitro_emitter_height(0x80131dac, 90) == 90);
    assert(nm_nitro_emitter_height(0x80131bc4, 220) == 220);
    // Enter the other WCW arena without rebooting. Reusing the same
    // guest list is safe only if both geometry and textures are refreshed.
    october=true;
    assert(stage()==base && readGuest<uint16_t>(base)==0x7150);
    assert(nm_nitro_file(ram,desc,megamix::venue::havocBadge,dest));
    assert(readGuest<uint32_t>(dest)==0x54455800);
    // Native white Arena label, full-size mat print and wholly opaque
    // pad. Swapping venues must restore the ordinary Nitro skirt pair.
    if (argc==3) {
        assert(nm_nitro_file(ram,desc,megamix::venue::label,dest));
        assert(nm_nitro_file(ram,desc,megamix::venue::havocLabel,dest+4096));
        assert(readGuest<uint32_t>(desc+8)==2096);
        assert(!std::memcmp(ram+0x200000,ram+0x201000,48));
        assert(std::memcmp(ram+0x200030,ram+0x201030,2048));
    }
    const auto sk=nm_nitro_list(ram,0x800507b4,0x80050360,8);
    assert(sk && readGuest<uint16_t>(sk+2)==0x7017);
    const auto emblem=readGuest<uint16_t>(sk+0x102);
    assert(nm_nitro_file(ram,desc,emblem+1,dest));
    const auto art=megamix::revenge::file(rom,0x3ab);
    assert(readGuest<uint32_t>(desc+8)==2056);
    checkBytes(dest+8,std::span(art).subspan(8));
    assert(nm_nitro_file(ram,desc,readGuest<uint16_t>(sk+2),dest));
    assert(readGuest<uint8_t>(dest+1)==4 && readGuest<uint8_t>(dest+2)==2);
    const auto mat=nm_nitro_list(ram,0x80050040,0x80050048,1);
    assert(mat && nm_nitro_file(ram,desc,readGuest<uint16_t>(mat),dest));
    assert(readGuest<uint8_t>(dest+1)==16 && readGuest<uint8_t>(dest+2)==16);
    const auto pad=nm_nitro_material(ram,0x7fa,0x7f9);
    assert(pad && nm_nitro_file(ram,desc,pad,dest));
    for (unsigned k=0;k<16;k++) assert(readGuest<uint16_t>(dest+2*k)&1);
    auto detailed=[&]{return nm_nitro_list(ram,0x800508a0,0x80050934,73);};
    assert(detailed()==closeup && part(0)==0x70db && part(1)==0x70dc);
    unsigned pieces=0;
    for (unsigned i=2;i<73;++i) {
        if (part(i)==0x7014 || part(i)==0x70dd) continue;
        ++pieces;
        assert(part(i)==0x7190+i && nm_nitro_file(ram,desc,part(i),dest));
        unsigned nv=readGuest<uint8_t>(dest+1),nf=readGuest<uint8_t>(dest+2);
        assert(nv && nv<=32 && nf && nf<=34);
        for (unsigned j=0;j<3*nf;++j) assert(readGuest<uint8_t>(dest+8+8*nv+j)<nv);
        auto p=readGuest<uint16_t>(closeup+0x100+2*i);
        assert(p>=0x7170 && p<=0x7184 && nm_nitro_file(ram,desc,p,other));
        assert(nm_nitro_file(ram,desc,p+1,other));
        assert(readGuest<uint32_t>(desc+8)==2056);
    }
    assert(pieces==27);
    writeGuest<uint32_t>(0x80159628,10);
    assert(detailed()==closeup && part(1)==0x70df);
    for (unsigned i=0;i<73;++i) assert(part(i)!=0x70dd);
    writeGuest<uint32_t>(0x80159628,0);
    october=false;
    january=true;
    assert(stage()==base);
    unsigned screens=0;
    for (unsigned i=0;i<8;i++) {
        const auto p=readGuest<uint16_t>(base+0x100+2*i);
        assert(p>=0x7202 && p<=0x7208);
        screens+=p==0x7208;
    }
    assert(screens && nm_nitro_file(ram,desc,megamix::venue::souledBadge,dest));
    assert(readGuest<uint32_t>(dest)==0x54455800);
    assert(nm_nitro_list(ram,0x800507b4,0x80050360,8)==sk);
    assert(readGuest<uint16_t>(sk+0x102)==0x720a);
    assert(nm_nitro_material(ram,0x7fa,0x7f9)==0x7210);
    assert(detailed()==closeup);
    screens=0;
    for (unsigned i=2;i<73;i++) {
        const auto p=readGuest<uint16_t>(closeup+0x100+2*i);
        if (part(i)==0x7014 || part(i)==0x70dd) continue;
        assert(nm_nitro_file(ram,desc,part(i),dest));
        unsigned nv=readGuest<uint8_t>(dest+1),nf=readGuest<uint8_t>(dest+2);
        assert(nv && nv<=32 && nf && nf<=32);
        for (unsigned j=0;j<3*nf;++j) assert(readGuest<uint8_t>(dest+8+8*nv+j)<nv);
        if (p==0x7208) { ++screens; assert(nv==4 && nf==2); }
        assert(nm_nitro_file(ram,desc,p,other) && nm_nitro_file(ram,desc,p+1,other));
    }
    assert(screens==1);
    january=false;
    july=true;
    assert(stage()==base && readGuest<uint16_t>(base)==0x7292);
    assert(readGuest<uint16_t>(base+0x100)==0x728a);
    assert(nm_nitro_list(ram,0x80050040,0x80050048,1)==mat);
    assert(readGuest<uint16_t>(mat+0x100)==0x728e);
    assert(nm_nitro_file(ram,desc,megamix::venue::bashBadge,dest));
    assert(readGuest<uint32_t>(dest)==0x54455800);
    assert(nm_nitro_list(ram,0x800507b4,0x80050360,8)==sk);
    assert(readGuest<uint16_t>(sk+0x102)==0x728c);
    assert(nm_nitro_material(ram,0x7fa,0x7f9)==0x7290);
    assert(detailed()==closeup && part(2)==0x72a2);
    // Validate actual guest buffers, including the two separate room lists.
    // Each screen occupies one quadrant of the same frame.
    unsigned quadrants=0;
    auto quadrant=[&](unsigned start) {
        unsigned minS=255,maxS=0,minT=255,maxT=0;
        for (unsigned n=start;n<start+4;n++) {
            unsigned u=readGuest<uint8_t>(dest+8+8*n+3),v=readGuest<uint8_t>(dest+8+8*n+4);
            minS=std::min(minS,u);maxS=std::max(maxS,u);
            minT=std::min(minT,v);maxT=std::max(maxT,v);
        }
        assert((minS==0 && maxS==32) || (minS==32 && maxS==63));
        assert((minT==0 && maxT==32) || (minT==32 && maxT==63));
        unsigned bit=1u<<((minS+2*minT)/32);
        assert(!(quadrants&bit));
        quadrants|=bit;
    };
    auto checkWall=[&](unsigned palette) {
        assert(nm_nitro_file(ram,desc,palette,other) && readGuest<uint32_t>(desc+8)==32);
        assert(nm_nitro_file(ram,desc,palette+1,other) && readGuest<uint32_t>(desc+8)==2056);
    };
    checkWall(0x729c);
    unsigned beachMeshes=0;
    for (unsigned i=2;i<73;i++) {
        if (part(i)==0x7014 || part(i)==0x70dd) continue;
        assert(part(i)==0x72a0+i);
        const auto p=readGuest<uint16_t>(closeup+0x100+2*i);
        assert(p==0x729c || (p>=0x72d0 && p<0x7300 && !(p&1)));
        assert(nm_nitro_file(ram,desc,p,other) && nm_nitro_file(ram,desc,p+1,other));
        assert(nm_nitro_file(ram,desc,part(i),dest));
        unsigned nv=readGuest<uint8_t>(dest+1),nf=readGuest<uint8_t>(dest+2);
        assert(nv && nv<=32 && nf && nf<=32);
        for (unsigned j=0;j<3*nf;++j) assert(readGuest<uint8_t>(dest+8+8*nv+j)<nv);
        if (p==0x729c) { assert(nv==4); quadrant(0); }
        ++beachMeshes;
    }
    assert(beachMeshes==23 && quadrants==15);
    july=false;
    december=true;
    checkWall(0x731c);
    assert(nm_nitro_file(ram,desc,megamix::venue::starBadge,dest));
    assert(readGuest<uint32_t>(dest)==0x54455800);
    assert(nm_nitro_material(ram,0x7fa,0x7f9)==0x731a);
    assert(stage()==base && readGuest<uint16_t>(base)==0x7320);
    quadrants=0;
    for (unsigned i=0;i<7;i++) {
        if (readGuest<uint16_t>(base+0x100+2*i)!=0x731c) continue;
        assert(nm_nitro_file(ram,desc,readGuest<uint16_t>(base+2*i),dest));
        assert(readGuest<uint8_t>(dest+1)==8);
        quadrant(0); quadrant(4);
    }
    assert(quadrants==15);
    quadrants=0;
    assert(detailed()==closeup);
    for (unsigned i=2;i<73;i++) {
        if (part(i)==0x7014 || part(i)==0x70dd) continue;
        assert(part(i)==0x7330+i);
        const auto p=readGuest<uint16_t>(closeup+0x100+2*i);
        assert(p==0x731c || (p>=0x7360 && p<0x7378 && !(p&1)));
        assert(nm_nitro_file(ram,desc,p,other) && nm_nitro_file(ram,desc,p+1,other));
        assert(nm_nitro_file(ram,desc,part(i),dest));
        unsigned nv=readGuest<uint8_t>(dest+1),nf=readGuest<uint8_t>(dest+2);
        assert(nv && nv<=32 && nf && nf<=32);
        for (unsigned j=0;j<3*nf;++j) assert(readGuest<uint8_t>(dest+8+8*nv+j)<nv);
        if (p==0x731c) { assert(nv==4); quadrant(0); }
    }
    assert(quadrants==15);
    december=false;
    february=true;
    assert(nm_nitro_list(ram,0x80050040,0x80050048,1)==mat);
    assert(readGuest<uint16_t>(mat)==0x7016 && readGuest<uint16_t>(mat+0x100)==0x720c);
    assert(nm_nitro_list(ram,0x800507b4,0x80050360,8)==sk);
    for (unsigned i=0;i<4;i++) {
        assert(readGuest<uint16_t>(sk+0x100+4*i)==0x741c);
        assert(!readGuest<uint16_t>(sk+0x102+4*i));
    }
    assert(nm_nitro_file(ram,desc,megamix::venue::superBadge,dest));
    assert(nm_nitro_material(ram,0x7fa,0x7f9)==0x7420);
    assert(stage()==base);
    for (unsigned i=0;i<8;i++) {
        if (i==2) {
            assert(readGuest<uint16_t>(base+2*i)==0x7014);
            assert(!readGuest<uint16_t>(base+0x100+2*i));
            assert(readGuest<uint16_t>(base+2*8)==0x7034);
            assert(readGuest<uint16_t>(base+2*10)==0x70e0);
            assert(readGuest<uint16_t>(base+2*11)==0x70e2);
            continue;
        }
        assert(readGuest<uint16_t>(base+2*i)==0x7430+i);
        assert(nm_nitro_file(ram,desc,readGuest<uint16_t>(base+0x100+2*i),other));
    }
    assert(detailed()==closeup);
    for (unsigned i=2;i<10;i++) {
        assert(part(i)==0x7440+i && nm_nitro_file(ram,desc,part(i),dest));
        unsigned n=readGuest<uint8_t>(dest+1),faces=readGuest<uint8_t>(dest+2);
        assert(n && n<=32 && faces && faces<=32);
        for (unsigned j=0;j<3*faces;j++) assert(readGuest<uint8_t>(dest+8+8*n+j)<n);
    }
    february=false;
    assert(nm_nitro_list(ram,0x800507b4,0x80050360,8)==sk);
    assert(readGuest<uint16_t>(sk+2)==0x7014 && !readGuest<uint16_t>(sk+0x102));
    assert(nm_nitro_material(ram,0x7fa,0x7f9)!=pad);
    assert(stage()==base && readGuest<uint16_t>(base)==0x7085);
    active = false;
    assert(nm_nitro_emitter_height(0x80131dac, 160) == 160);
    assert(nm_nitro_lighting(ram, 0x101) == 0x101);
    for (uint32_t i=0x7000; i<=0x70ff; ++i) {
        if ((i==0x70c1 && argc==3) || (i>=0x70c2 && i<=0x70c7)) {
            assert(nm_nitro_file(ram,desc,i,dest));
            assert(readGuest<uint32_t>(dest)==0x54455800);
            assert(readGuest<uint32_t>(desc+8)==(i==0x70c1 ? 2096 : 2576));
            continue;
        }
        assert(!nm_nitro_file(ram,desc,i,0));
        assert(!nm_nitro_file(ram,desc,i,dest));
    }
    if (argc==3) {
        using namespace megamix::venue;
        std::set<std::vector<uint8_t>> labels;
        const unsigned firstLabel=count!=reserved ? brand : numbered;
        if constexpr (count!=reserved) assert(!nm_nitro_file(ram,desc,numbered,dest));
        for (unsigned i=firstLabel;i<track+2;i++) {
            assert(nm_nitro_file(ram,desc,i,dest));
            assert(readGuest<uint32_t>(dest)==0x54455800);
            const unsigned n=readGuest<uint32_t>(desc+8);
            assert(n==(i<track ? 2096 : 304));
            labels.emplace(ram+0x200000,ram+0x200000+n);
        }
        assert(labels.size()==track+2-firstLabel && !nm_nitro_file(ram,desc,track+2,dest));
    }
    assert(nm_nitro_badge(ram,0x801252b6,dest) == dest);
    assert(!stage());
    std::puts("Nitro, Halloween Havoc, Souled Out, Bash at the Beach, Starrcade and SuperBrawl VIII, both stage lists and arena isolation checks passed.");
}
