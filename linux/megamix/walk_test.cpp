// Standalone state-machine tests. No game, cartridge data or video device needed.
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include "megamix/registry.h"
#include "megamix/revenge.h"
#include "megamix/walk.h"

namespace {
std::array<uint8_t, 8*1024*1024> ram;
std::array<uint8_t, 4+98*74> sample;
unsigned phase, tick, stops, switches, drained;
bool ddp;
constexpr unsigned actor = 0x280000;
void set(unsigned index, uint32_t value) {
    std::memcpy(ram.data()+index, &value, 4);
}
uint32_t readWord(unsigned index) {
    uint32_t value;
    std::memcpy(&value, ram.data()+index, 4);
    return value;
}
uint16_t anim() {
    return uint16_t(readWord(actor+0x2f0));
}
void update(unsigned state) {
    recomp_context ctx{};
    ctx.r4 = state;
    nm_walk_begin(ram.data(), &ctx);
    nm_walk_draw(ram.data());
}
}

namespace megamix {
bool isDdp(unsigned player) { return ddp && player == 0; }
std::span<const uint8_t> ddpMotion(unsigned file) {
    if (file == 0x1d11) return sample;
    return {};
}
}

extern "C" {
void nm_megamix_entrance(uint8_t*, unsigned, unsigned, unsigned p, unsigned t, unsigned) {
    phase = p;
    tick = t;
    if (!p) ++stops;
}
void func_8001E7A4(uint8_t*, recomp_context* c) { assert(c->r4 == 1); ++switches; }
void func_8002173C(uint8_t*, recomp_context* c) { assert(!c->r4); }
void func_8011D2F8(uint8_t*, recomp_context* c) { assert(!c->r4); }
void func_80011A54(uint8_t*, recomp_context* c) {
    assert(c->r4 == 0x43e4);
    c->r2 = 259;
}
void func_80012B24(uint8_t*, recomp_context*) { ++drained; }
}

int main() {
    set(0x106128, 0x80000000+actor);
    set(0xa4038, 4);
    set(0x1066dc, 8);
    set(0x9ed18, 286);
    ram[0xbd5a0 ^ 3] = 1;
    update(5);
    assert(phase == 5 && !switches);
    update(29);
    update(29);
    assert(stops == 1);

    ram[0xbd5a0 ^ 3] = 0;
    update(3);
    assert(phase == 3 && !tick);
    update(4);
    assert(phase == 4 && !tick);
    update(5);
    assert(phase == 6 && !tick && switches == 1 && anim() == 0x4468);
    unsigned slides = 0;
    bool drop = false;
    for (int i=0; i<850 && !readWord(0xa10d4); ++i) {
        update(5);
        if (anim() == 0x2e4d) ++slides;
        if (phase == 7 && tick == 228) drop = anim() == 0x43e4;
    }
    assert(slides == 35 && drop && readWord(0xa10d4) == 2);
    set(0xa10d4, 0x80);
    update(5);
    assert(readWord(0xa10d4) == 0x80); // never defeat Start
    update(29);
    assert(stops == 2);

    ddp = true;
    set(0xa10d4, 0);
    set(0x1066dc, 4);
    set(0x9ed18, 0);
    sample[3] = 147;
    sample[4] = 0xab;
    sample[4+98] = 0xcd;
    update(4);
    assert(readWord(0x9ed18) == 210);
    for (unsigned i=0; i<24; ++i) update(5);
    assert(anim() == 0x6d11);

    constexpr unsigned slot = 0x69f20;
    recomp_context ctx{};
    ctx.r5 = 0x4468;
    assert(!nm_motion_frame(ram.data(), &ctx, 1));
    ctx.r5 = 0x6d11;
    set(slot+8, 0x80100000);
    set(slot+0x14, 100);
    ram[(slot+3)^3] = 1;
    assert(nm_motion_frame(ram.data(), &ctx, 1));
    assert(drained == 1 && !readWord(slot+0x14) && ram[0x100000^3] == 0xab);
    set(slot+4, 0x6d110001);
    assert(nm_motion_frame(ram.data(), &ctx, 0) && ram[0x100000^3] == 0xcd);
    ctx.r4 = 0x6d11;
    assert(nm_motion_header(&ctx, 0) && ctx.r2 == 147);
    sample[3] = 0;
    assert(!nm_motion_header(&ctx, 0));
    sample[3] = 147;
    ddp = false;
    assert(!nm_motion_header(&ctx, 0));
    nm_walk_stop(ram.data());
    assert(stops == 3);

    // The imported bytes remain accessible to the donor reader. An ordinary
    // slot must still use the stock decoder, including on a later exhibition.
    set(0xa4038, 1);
    update(3);
    update(4);
    assert(!nm_motion_header(&ctx, 0) && !nm_motion_resolve(&ctx));
    ctx.r4 = 0;
    assert(!nm_motion_frame(ram.data(), &ctx, 1));
    assert(!nm_motion_status(ram.data(), &ctx));
    set(0x106370, 1);
    set(0x1066dc, 8);
    set(0x9ed18, 286);
    update(5);
    assert(phase == 5 && switches == 1);
    update(29);
}
