#include <cstring>
#include "megamix/cue.h"
#include "megamix/entrance_frame.h"
#include "megamix/pyro.h"

extern "C" void func_80027884(uint8_t*, recomp_context*);
extern "C" void func_800173C0(uint8_t*, recomp_context*);

namespace {
using namespace megamix::pyro;

// The entrance script and animation commands run on the game thread, once
// per simulation tick. Only the resulting clocks cross to the renderer.
struct Playback {
    uint32_t effect = 0;
    unsigned phase = 0;
    int tick = 0;
    int first = -1;
    int blast = -1;
    int lastSound = -1;
    bool flat = false;
    unsigned venue = 0, groups = 0;
    bool sky = false;

    float elapsed(int start) const {
        return start < 0 ? -1.f : float(tick - start) / 30.f;
    }
    void publish() const {
        // Rev 1 starts the Dudley battery at 90. Lead that command by one
        // second, then let the last sparks coast through the native blast.
        // Only the real command can start the charge clock or play a sound.
        constexpr int impact = 90, launch = impact - 30;
        if (sky && tick >= launch && tick < impact + 9) {
            const float flight = first < 0 ? std::min(1.f,elapsed(launch)) : 1.f+elapsed(first);
            setCue(kDudleySky,true,elapsed(first),false,flight,flat,venue,groups);
            return;
        }
        setCue(effect, true, elapsed(first), phase == 7, elapsed(blast), flat, venue, groups);
    }
} playback;

// The RAW script resets the arena palette to white each tick in its
// opening shot. The red preset normally begins on the separate walkout
// set. Carry the actual ignition across both cameras and the movie.
struct HouseLights {
    bool active = false;
    bool ignited = false;
    unsigned wash=0;
    bool bow=false;
    bool neutral=false;
    bool ice=false;
    unsigned recovery = 0;
} lights;

// The entrance overlay keeps these halfwords across entrants, including
// a skip. Restore only our own palette, leaving any newer stock cue alone.
constexpr uint16_t cold[]={23,45,119};
void releaseIce(uint8_t* ram) {
    if (!ram || !lights.ice) return;
    uint16_t saved[3];
    for (unsigned i=0;i<3;i++) std::memcpy(saved+i,ram+((0x1056d4+2*i)^2),2);
    if (std::memcmp(saved,cold,sizeof cold)) return;
    constexpr uint16_t neutral=127;
    for (unsigned i=0;i<3;i++) std::memcpy(ram+((0x1056d4+2*i)^2),&neutral,2);
}

constexpr unsigned postDrop = 228; // hand drop in the 0x43e4 ring pose
constexpr unsigned fireSound = 0x40d;


void play(uint8_t* ram, const recomp_context* ctx, unsigned sound, unsigned level=128) {
    if (playback.lastSound == playback.tick) return;
    playback.lastSound = playback.tick;
    // Route through the game's effect bank, volume and voice allocation.
    // Preserve the incoming guest registers, including the script argument.
    auto args = *ctx;
    args.r4 = sound;
    func_800173C0(ram, &args);
    // Apply the gain to this voice alone, using the same handle-based
    // control as the native crowd routine. Zero means allocation failed.
    if (level!=128 && int32_t(args.r2)>0) {
        auto voice=*ctx;
        voice.r4=args.r2;
        voice.r5=level;
        func_80027884(ram,&voice);
    }
}

}

namespace megamix::cue {
void clear(uint8_t* ram) {
    releaseIce(ram);
    lights = {};
    steadyHouse.store(false,std::memory_order_relaxed);
    layers::entrance.store(false, std::memory_order_relaxed);
    playback = {};
    pyro::setCue(0, false, 0);
}

void update(uint8_t* ram, const recomp_context* ctx, uint32_t effect,
            unsigned phase, unsigned tick, bool flat, int poseFrame, unsigned venue) {
    // The native 4B theme and 4C reel bytes resolve to a pattern before
    // state 3. Follow that decision for every actor, including created
    // wrestlers. Keep walkout choreography separate from stage effects.
    uint32_t profile;
    std::memcpy(&profile,ram+0x133c2c,sizeof(profile));
    const auto preset=stagePreset(profile);
    const bool stock=stockOnly();
    if (lights.ice && (stock || effect!=kGlacier || phase<3 || phase>7)) clear(ram);
    if (!stock && effect==kGlacier && phase>=3 && phase<=7) {
        layers::entrance.store(true,std::memory_order_relaxed);
        playback={};
        lights={};
        lights.ice=true;
        steadyHouse.store(true,std::memory_order_relaxed);
        const bool routine=phase==7 && tick>=iceCentre;
        unsigned group=phase<=4?1:phase==5?2:routine?4:3;
        const float seconds=(routine?tick-iceCentre:tick)/30.f;
        const float snow=phase>=6 && poseFrame>=0 ? poseFrame/30.f : -1.f;
        setCue(kGlacier,true,seconds,phase>=6,snow,flat,venue,group);
        return;
    }
    if (!stock && phase==5 && playback.effect==kTazz && playback.blast>=0)
        playback={kHaze,5};
    if (!stock && phase==5 && playback.effect==kHaze && tick<120) {
        setCue(kHaze,true,tick/30.f,false,-1,flat,venue);
        return;
    }
    if (!stock && phase==4 && playback.effect==kTazz && playback.blast>=0) {
        playback.phase=4;
        setCue(0,false,0);
        return;
    }
    // ORIGINAL3 shares the stage script. Only the two roster entrances
    // with that script still selected get the overhead flare.
    if (!stock && (effect==kBooker || effect==kGoldberg)) {
        layers::entrance.store(phase>=3 && phase<=7,std::memory_order_relaxed);
        lights={};
        if (playback.phase!=phase || playback.effect!=effect || int(tick)<playback.tick)
            playback={effect,phase};
        playback.tick=int(tick);
        steadyHouse.store(false,std::memory_order_relaxed);
        // NW2E 1D15 throws both hands overhead around key 13. The
        // non-looping walkout clock supplies exactly one ignition.
        const int at=effect==kBooker ? 23 : 0;
        bool show=phase==5 && poseFrame>=at;
        if (show && poseFrame==at && playback.lastSound<at) {
            // Leave room for Booker’s roar over the sustained flame effect.
            play(ram,ctx,fireSound,effect==kBooker ? 80 : 128);
            playback.lastSound=at;
        }
        // Match the three salvos in pyro_emitters.hlsli at 30 game ticks/s.
        if (show && effect==kGoldberg && (poseFrame==336 || poseFrame==382 || poseFrame==401) &&
            playback.lastSound<poseFrame) {
            play(ram,ctx,0x410);
            playback.lastSound=poseFrame;
        }
        setCue(effect,show,float(poseFrame-at)/30.f,false,-1,flat,venue);
        return;
    }
    const bool sky = phase==3 && effect==kDudleySky && preset==kDudleys;
    if (phase==3 && effect!=kDiamond && (preset || effect!=kWater)) effect=preset;
    layers::entrance.store(phase >= 3 && phase <= 7, std::memory_order_relaxed);
    if (effect == kKane && !pyro::stockOnly() && phase >= 3 && phase <= 7) {
        if (phase == 3 && !tick) lights = {};

        lights.active = lights.ignited || (phase == 3 && (profile & 0x70) == 0x10);
        if (phase == 7) {
            // Match hotColumn in pyro_emitters.hlsli. Return to the
            // neutral 0x7f over 24 simulation ticks after the jets end.
            const auto end = postDrop + (extended() ? 46 : 32);
            lights.recovery = tick > end ? std::min(tick - end, 24u) : 0;
        }
    } else lights = {};
    // The stock palette and ray-traced bulbs have independent clocks.
    // Hold preset bulb intensity only while Kane owns the house lights.
    steadyHouse.store(lights.active,std::memory_order_relaxed);
    // Keep late walkouts out of the stage script's last colour hold.
    if (effect==0 && (phase==6 || phase==7)) lights.neutral=true;
    if (!pyro::stockOnly() && (effect==kWater || (effect==kDiamond && phase==3))) {
        playback={};
        if (effect==kWater) {
            lights.wash=phase>=3 && phase<=7 ? tick+1 : 0;
            lights.bow=phase==5 && poseFrame>=0 && poseFrame<128;
            setCue(kWater,poseFrame>=0,poseFrame/30.f,phase==7);
        } else setCue(kCanopy,true,tick/30.f);
        return;
    }
    const bool stage = phase == 3 && effect && effect==preset;
    const bool posts = phase == 7 && effect == kKane;
    const bool diamond = phase == 5 && effect == kDiamond && poseFrame >= 0;
    if (pyro::stockOnly() || !(stage || posts || diamond)) {
        playback = {};
        pyro::setCue(0, false, 0);
        return;
    }
    if (phase != playback.phase || effect != playback.effect || int(tick) < playback.tick)
        playback = {effect, phase};
    playback.venue = venue;
    playback.sky = sky;
    playback.flat = flat;
    playback.tick = int(tick);
    // NW2E 1D11: both hands cross the torso between samples 72 and
    // 76. Fire three charges together with a single native blast voice.
    if (diamond && poseFrame == 74 && playback.first < 0) {
        playback.first = int(tick);
        play(ram, ctx, 0x410);
    }
    if (phase == 7 && tick == postDrop) {
        playback.first = postDrop;
        play(ram, ctx, fireSound);
    }
    playback.publish();
}
}

// Observe the actual Rev 1 script dispatch at 8010BAC8. It runs in the
// arena establishing shot, before the full-screen movie. A skip therefore
// cannot queue an explosion on the subsequent close-up or the next player.
extern "C" void nm_cue_stage_group(uint8_t* ram, const recomp_context* ctx) {
    if (playback.phase != 3) return;
    uint32_t profile;
    std::memcpy(&profile, ram + 0x133c2c, sizeof(profile));
    const unsigned pattern = profile & 0x70;
    const unsigned group = unsigned(ctx->r4);
    if (!pattern || stagePreset(pattern)!=playback.effect || group>2) return;
    if (playback.effect==kTazz) {
        if (group==1) playback.blast=playback.tick;
        else if (group!=0) return;
    } else if (group && playback.effect!=kDudleys) return;
    if (group==0 && playback.first<0) playback.first=playback.tick;
    playback.groups|=1u<<group;
    if (playback.effect==kKane) lights.active=lights.ignited=true;
    playback.publish();
}

// Run after the stock flash updates and before the scene consumes its
// three native halfword channels. Leave the movie, HUD and fades alone.
extern "C" void nm_cue_house_lights(uint8_t* ram) {
    if (lights.ice) {
        for (unsigned i=0;i<3;i++) std::memcpy(ram+((0x1056d4+2*i)^2),cold+i,2);
        return;
    }
    if (lights.wash || lights.neutral) {
        // Sweep the physical venue lights smoothly on non-RT displays too.
        for (unsigned i=0; i<3; ++i) {
            const float wave=std::cos(0.092f*lights.wash+2.0944f*i);
            const uint16_t level=lights.neutral ? 127 : uint16_t(lights.bow ? 79+48*wave : 91+34*wave);
            std::memcpy(ram+((0x1056d4+2*i)^2),&level,sizeof level);
        }
        return;
    }
    if (!lights.active) return;
    float t = float(lights.recovery) / 24.f;
    t = t*t*(3.f-2.f*t);
    for (unsigned i=0;i<3;i++) {
        const unsigned red = i ? 31u : 95u; // Rev 1 preset 0x500
        uint16_t level = lights.ignited ? uint16_t(red + (127-red)*t + 0.5f) : 16;
        std::memcpy(ram+((0x1056d4+2*i)^2),&level,sizeof level);
    }
}

// Skip just the superseded billboard draw. The original effects still
// advance and issue their light flashes and single 0x40D/0x410 sounds.
extern "C" int nm_cue_replaces_sprite(unsigned type) {
    if (playback.phase != 3) return 0;
    if (playback.effect == kKane) return type == 3 && playback.first >= 0;
    if (playback.first>=0) {
        if (playback.effect==kDudleys || playback.effect==kJericho) return type==4 || type==11;
        if (playback.effect==kOriginal2 || playback.effect==kOriginal7) return type==4;
    }
    if (playback.effect == kTazz)
        return (type == 7 && playback.first >= 0) || (type == 11 && playback.blast >= 0);
    return 0;
}
