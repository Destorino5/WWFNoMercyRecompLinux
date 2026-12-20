// Standalone, with a private, synthetic guest. Supply a canonical NW2E image.
#include "media.h"
#include "panel.h"
#include "nitro.h"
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
uint32_t nm_nitro_badge(uint8_t*,uint32_t,uint32_t);
void nm_nitro_ropes(uint8_t*,uint32_t,uint32_t);
void nm_nitro_frame(uint8_t*);
}
static bool active;
static std::shared_ptr<const megamix::media::Frame> movie;
bool megamix::isNitro() { return active; }
std::shared_ptr<const megamix::media::Frame> megamix::media::frame() { return movie; }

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

int main(int argc, char** argv) {
    assert(argc == 2);
    std::ifstream in(argv[1],std::ios::binary);
    std::vector<uint8_t> rom(0x1000000);
    assert(in.read(reinterpret_cast<char*>(rom.data()),rom.size()));
    assert(!megamix::initNitro({}));
    rom[0x374b6] ^= 1;
    assert(!megamix::initNitro(rom) && !megamix::nitroReady());
    rom[0x374b6] ^= 1;
    assert(megamix::initNitro(rom) && megamix::nitroReady());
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
    assert(key == readGuest<uint16_t>(closeup+0x100+18) && key != 0x708b);
    writeGuest<uint32_t>(0x8008400c,dest);
    nm_nitro_ropes(ram,dest,0);
    for (unsigned i=0; i<84; ++i)
        assert(readGuest<uint32_t>(dest+16*i+12) == (rom[0x37924+i%4]*0x01010100u | 255));
    writeGuest<uint16_t>(0x801252b6,0x4673);
    auto badge = nm_nitro_badge(ram,0x801252b6,dest);
    assert(badge != dest && readGuest<uint32_t>(badge) == 0x54455800);
    auto original = megamix::revenge::file(rom,0x36c);
    auto palette = megamix::revenge::file(rom,0x36b);
    checkBytes(badge+16,palette);
    checkBytes(badge+48,std::span(original).subspan(8));
    assert(nm_nitro_badge(ram,0x80125280,dest) == dest);

    constexpr uint32_t tex = 0x80210000, pal = 0x80212000, node = 0x80213000;
    assert(nm_nitro_file(ram,desc,key+1,tex));
    assert(nm_nitro_file(ram,desc,key,pal));
    writeGuest<uint32_t>(0x80047eb4,node);
    writeGuest<uint32_t>(node,node+12);
    writeGuest<uint32_t>(node+4,tex);
    writeGuest<uint16_t>(node+8,key+1);
    writeGuest<uint16_t>(node+10,1);
    writeGuest<uint32_t>(node+16,pal);
    writeGuest<uint16_t>(node+20,key);
    writeGuest<uint16_t>(node+22,1);
    auto clip = std::make_shared<megamix::media::Frame>();
    clip->width=640; clip->height=360;
    clip->rgba.assign(640*360*4,255);
    for (auto objects : {0x8007d890u,0x8007b8a0u}) {
        auto display = objects == 0x8007d890 ? 0x8007d88c : 0x8007b898;
        writeGuest<uint32_t>(display,dest);
        writeGuest<uint32_t>(objects+9*0x34+0x20,tex);
        writeGuest<uint32_t>(objects+9*0x34+0x24,pal);
        movie = clip;
        nm_nitro_frame(ram);
        assert(readGuest<uint32_t>(tex) == 0x3f3f0010);
        assert(readGuest<uint16_t>(pal) == 1);
        for (int y=0; y<64; ++y)
            assert((readGuest<uint32_t>(tex+8+32*y) != 0) == (14<=y && y<50));
        std::array<uint8_t,4096> tmem{};
        for (unsigned i=0; i<2048; ++i)
            tmem[i ^ ((i & 32) ? 4 : 0)] = readGuest<uint8_t>(tex+8+i);
        for (unsigned i=0; i<32; ++i)
            tmem[2048+(i/2)*8+(i%2)] = readGuest<uint8_t>(pal+i);
        auto high = megamix::panel::render(tmem.data(),0);
        assert(high.size() == 640 * 640 * 4 && high[0] == 0 && high[3] == 255);
        assert(high[640*140*4] == 255 && high[640*500*4] == 0);
        assert(!megamix::panel::match(tmem.data(),1));
        tmem[43] ^= 1;
        assert(!megamix::panel::match(tmem.data(),0));
        tmem[43] ^= 1;
        movie.reset();
        nm_nitro_frame(ram);
        assert(!megamix::panel::match(tmem.data(),0));
        checkBytes(tex+8,std::span(original).subspan(8));
        checkBytes(pal,palette);
        writeGuest<uint16_t>(node+10,0);
        movie = clip;
        nm_nitro_frame(ram);
        checkBytes(pal,palette);
        writeGuest<uint16_t>(node+10,1);
        writeGuest<uint32_t>(display,0);
    }
    active = false;
    for (uint32_t i=0x7000; i<=0x70ff; ++i) {
        assert(!nm_nitro_file(ram,desc,i,0));
        assert(!nm_nitro_file(ram,desc,i,dest));
    }
    assert(nm_nitro_badge(ram,0x801252b6,dest) == dest);
    assert(!stage());
    std::puts("Nitro venue, entrance, cache ownership and local playback checks passed.");
}
