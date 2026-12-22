// Standalone game-thread tests. No assets, audio hardware or Vulkan required.
#include <array>
#include <cassert>
#include <cmath>
#include <cstring>
#include "megamix/cue.h"
#include "megamix/entrance_frame.h"
#include "megamix/pyro.h"

namespace {
std::array<uint8_t, 0x140000> ram;
recomp_context ctx{};
unsigned sounds, last, voiceChanges;
void profile(uint32_t bits) {
    std::memcpy(ram.data() + 0x133c2c, &bits, sizeof(bits));
}
void tick(uint32_t effect, unsigned phase, unsigned t, bool flat = false) {
    megamix::cue::update(ram.data(), &ctx, effect, phase, t, flat);
}
void group(unsigned number) {
    ctx.r4 = number;
    nm_cue_stage_group(ram.data(), &ctx);
    assert(ctx.r4 == number);
}
}

extern "C" void func_800173C0(uint8_t* r, recomp_context* args) {
    assert(r == ram.data());
    ++sounds;
    last = args->r4;
    args->r4 = 0xffff;
    args->r2 = 73;
}

extern "C" void func_80027884(uint8_t* r, recomp_context* args) {
    assert(r==ram.data() && args->r4==73 && args->r5==80);
    ++voiceChanges;
}

int main() {
    using namespace megamix::pyro;
    namespace layers = megamix::layers;
    constexpr unsigned a = 0x38f800, b = 0x3c7c00;
    layers::rendered(5, a, true);
    assert(!layers::repeatedBackdrop(5, a, a));
    // The partial-frame guard also applies on a walk with no pyro.
    tick(0, 6, 0);
    layers::rendered(6, a, true);
    assert(layers::repeatedBackdrop(6, a, a));
    assert(!layers::repeatedBackdrop(6, a, b));
    assert(!layers::repeatedBackdrop(6, b, b));
    assert(!layers::repeatedBackdrop(7, a, a));
    layers::rendered(7, a, false);
    assert(!layers::repeatedBackdrop(6, a, a));
    layers::rendered(8, b, true);
    megamix::cue::clear();
    assert(!layers::repeatedBackdrop(8, b, b));

    profile(0x625);
    if (stockOnly()) {
        profile(0x30);
        tick(kDudleySky,3,76);
        assert(!readCue().id);
        tick(kDudleySky,3,90);
        group(0);
        assert(!readCue().id && !nm_cue_replaces_sprite(4));
        profile(0x625);
        tick(kTazz, 3, 15);
        group(0);
        assert(!readCue().id && !nm_cue_replaces_sprite(7));
        tick(kKane, 7, 228);
        assert(!readCue().id && !sounds);
        return 0;
    }

    for (unsigned t = 0; t <= 345; ++t) {
        tick(kTazz, 3, t);
        if (t < 300 && t % 28 == 15) {
            group(0);
            group(0);
            assert(!sounds);
        }
        if (t == 315) group(1);
        const Cue c = readCue();
        assert(c.id == (t < 15 ? 0 : kTazz));
        assert(!c.ring && !nm_cue_replaces_sprite(3));
        assert(nm_cue_replaces_sprite(7) == (t >= 15));
        assert(nm_cue_replaces_sprite(11) == (t >= 315));
        if (t >= 15) assert(std::abs(c.seconds - float(t-15)/30.f) < .001f);
        if (t >= 315) assert(std::abs(c.explosionSeconds - float(t-315)/30.f) < .001f);
        else assert(c.explosionSeconds < 0);
    }
    assert(!sounds); // native explosion sound remains game-owned
    tick(kTazz, 4, 0);
    assert(!readCue().id && !nm_cue_replaces_sprite(11));
    tick(kTazz, 5, 0);
    assert(readCue().id==kHaze);
    tick(kTazz, 5, 120);
    assert(!readCue().id);
    profile(0);
    tick(0, 3, 15);
    group(0);
    assert(!readCue().id && !sounds);

    // The flight may overlap the battery, but cannot trigger it. Check
    // RAW, SmackDown and flat Nitro (which shares RAW's venue number).
    profile(0x30);
    for (unsigned set=0;set<3;set++) {
        megamix::cue::clear();
        for (unsigned t=0;t<=130;t++) {
            megamix::cue::update(ram.data(),&ctx,kDudleySky,3,t,set==1,-1,set==2?2:0);
            if (t<=90) assert(!nm_cue_replaces_sprite(4));
            if (t==90 || t==110 || t==130) group((t-90)/20);
            const Cue c=readCue();
            if (t<60) { assert(!c.id); continue; }
            assert(c.venue==(set==2?2u:0u) && c.flat==(set==1));
            assert(c.id==(t<99?kDudleySky:kDudleys) && c.rig()==64);
            if (t<99) assert(std::abs(c.explosionSeconds-float(t-60)/30.f)<.001f);
            else assert(c.explosionSeconds<0);
            if (t<90) assert(c.seconds<0 && !c.groups);
            else {
                assert(std::abs(c.seconds-float(t-90)/30.f)<.001f);
                assert(c.groups==(t<110?1u:t<130?3u:7u) && nm_cue_replaces_sprite(4));
            }
        }
    }
    tick(kDudleySky,3,70);
    tick(0,4,0);
    group(0);
    assert(!readCue().id && !sounds);
    tick(0,3,80);
    assert(!readCue().id);
    tick(0,3,90);
    group(0);
    assert(readCue().id==kDudleys && readCue().explosionSeconds<0);
    profile(0x40);
    tick(kDudleySky,3,70);
    assert(!readCue().id);
    group(0);
    assert(readCue().id==kJericho);
    megamix::cue::clear();

    // Created wrestlers use the selected theme, including the special
    // Jericho video override. An ordinary theme has no pyro even on Kane.
    for (unsigned i=1;i<=6;++i) {
        profile(i*16);
        megamix::cue::update(ram.data(), &ctx, 0, 3, 0, true, -1, 6);
        assert(!readCue().id);
        group(0);
        assert(readCue().id==stagePreset(i*16) && readCue().venue==6);
        if (i==3) {
            group(1); group(2);
            assert(readCue().groups==7 && nm_cue_replaces_sprite(11));
        }
        assert(nm_cue_replaces_sprite(4)==(i>=3));
        megamix::cue::clear();
    }
    assert(!sounds);
    profile(0);
    // A skipped stock
    // dispatch never fires just because its nominal tick was reached.
    tick(kKane, 3, 90);
    group(0);
    assert(!readCue().id);
    profile(0x514);
    auto levels=[] {
        nm_cue_house_lights(ram.data());
        std::array<uint16_t,3> c;
        for (unsigned i=0;i<3;i++) std::memcpy(&c[i],ram.data()+((0x1056d4+2*i)^2),2);
        return c;
    };
    profile(0);
    const std::array<uint16_t,3> blue{23,45,119}, white{127,127,127};
    for (unsigned phase:{3u,5u,6u,7u}) {
        tick(kGlacier,phase,10);
        assert(levels()==blue);
        if (phase==5) megamix::cue::clear(ram.data());
        tick(0,3,0);
        assert(levels()==white && !readCue().id);
    }
    tick(kGlacier,3,0);
    assert(levels()==blue);
    ram[0x1056d6]=42;
    megamix::cue::clear(ram.data());
    assert(levels()[0]==42);
    profile(0x514);
    tick(kKane, 3, 0);
    tick(kKane, 3, 90);
    assert((levels()==std::array<uint16_t,3>{16,16,16}));
    assert(!readCue().id);
    group(0);
    assert(readCue().id == kKane && nm_cue_replaces_sprite(3));
    assert(!nm_cue_replaces_sprite(7) && !sounds);
    const std::array<uint16_t,3> red{95,31,31};
    assert(levels()==red);
    tick(kKane, 4, 0);
    assert(levels()==red);
    tick(kKane, 5, 5);
    assert(levels()==red && readCue().steady);
    assert(!readCue().id && !nm_cue_replaces_sprite(3));
    tick(kKane, 7, 227);
    assert(!readCue().id);
    tick(kKane, 7, 228);
    tick(kKane, 7, 228);
    assert(readCue().ring && sounds == 1 && last == 0x40d);
    tick(kKane, 7, 229);
    assert(readCue().ring && readCue().seconds > 0 && sounds == 1);
    const unsigned end=228+(extended()?46:32);
    tick(kKane,7,end);
    assert(levels()==red);
    auto prior=red;
    for (unsigned i=1;i<=24;i++) {
        tick(kKane,7,end+i);
        auto c=levels();
        assert(c[0]>=prior[0] && c[1]>=prior[1] && c[1]==c[2] && c[1]-prior[1]<=6);
        prior=c;
    }
    assert((prior==std::array<uint16_t,3>{127,127,127}));
    megamix::cue::clear();
    ram[0x1056d6]=42;
    assert(!readCue().id && !readCue().steady && levels()[0]==42);
    profile(0x625);
    tick(kKane,3,0);
    assert(levels()[0]==42);
    profile(0x514);
    tick(kKane,3,0);
    assert(levels()[0]==16);
    tick(kKane,4,0);  // skipped before dispatch
    ram[0x1056d6]=54;
    assert(levels()[0]==54);
    profile(0);
    tick(0,3,0);
    assert(levels()[0]==54);
    // A flat venue keeps the original command and sound clock.
    profile(0x514);
    tick(kKane,3,90,true);
    group(0);
    assert(readCue().id == kKane && readCue().flat);
    profile(0x625);
    tick(kTazz,3,15,true);
    group(0);
    assert(readCue().id == kTazz && readCue().flat && last == 0x40d);
    for (bool flat : {false,true}) {
        const unsigned before=sounds;
        const unsigned start=flat ? 200 : 55;
        auto pose=[&](int frame) {
            megamix::cue::update(ram.data(), &ctx, kDiamond, 5, start+frame, flat, frame);
        };
        pose(73);
        assert(!readCue().id && before==sounds);
        pose(74); pose(74);
        assert(readCue().id==kDiamond && readCue().flat==flat && readCue().seconds==0);
        assert(sounds==before+1 && last==0x410);
        pose(104);
        assert(readCue().seconds==1 && sounds==before+1);
        tick(kDiamond,6,0);
        assert(!readCue().id);
        pose(90);
        assert(!readCue().id && sounds==before+1);
    }
    {
        auto winter=[&](unsigned phase,unsigned t,int snow) {
            megamix::cue::update(ram.data(),&ctx,kGlacier,phase,t,true,snow,10);
            return readCue();
        };
        auto a=winter(3,15,-1);
        assert(a.id==kGlacier && !a.ring && a.groups==1 && a.explosionSeconds<0);
        assert(winter(5,208,-1).groups==2);
        assert(winter(6,300,199).groups==3);
        auto b=winter(7,iceCentre+121,824);
        assert(b.ring && b.groups==4 && b.rig()==16384u);
        assert(std::abs(b.seconds-121.f/30)<.002f && std::abs(b.explosionSeconds-824.f/30)<.002f);
        megamix::cue::clear();
        assert(!readCue().id);
    }
    assert(!voiceChanges);
    for (auto id:{kBooker,kGoldberg}) {
        const int fire=id==kBooker ? 23 : 0;
        const auto before=sounds;
        auto draw=[&](int t){
            megamix::cue::update(ram.data(),&ctx,id,5,200+t,true,t,10);
        };
        draw(fire-1);
        assert(!readCue().id && sounds==before);
        draw(fire); draw(fire);
        assert(readCue().id==id && readCue().seconds==0 && readCue().venue==10);
        assert(sounds==before+1);
        assert(voiceChanges==1);
        if (id==kGoldberg) {
            draw(270);
            assert(readCue().seconds==9.f && sounds==before+1);
            draw(336); draw(336);
            assert(sounds==before+2 && last==0x410 && readCue().id==id);
            draw(382); draw(382); draw(401); draw(401); draw(423);
            assert(sounds==before+4 && last==0x410 && readCue().id==id);
            draw(424);
            assert(!readCue().id);
        } else {
            draw(119);
            assert(sounds==before+1 && readCue().id==id && readCue().seconds>3.f);
        }
        tick(id,6,0);
        assert(!readCue().id);
    }
}
