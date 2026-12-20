#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <span>
#include "megamix/registry.h"
#include "megamix/revenge.h"
#include "megamix/walk.h"

extern "C" {
void func_8001E7A4(uint8_t*, recomp_context*);
void func_8002173C(uint8_t*, recomp_context*);
void func_8011D2F8(uint8_t*, recomp_context*);
void func_80012B24(uint8_t*, recomp_context*);
void func_80011A54(uint8_t*, recomp_context*);
}

namespace {
// US Rev 1. RDRAM stores words in host order and sub-word fields in N64 order.
uint32_t word(const uint8_t* r, unsigned offset) {
    uint32_t value;
    std::memcpy(&value, r + offset, 4);
    return value;
}
uint16_t half(const uint8_t* r, unsigned offset) {
    uint16_t value;
    std::memcpy(&value, r + (offset ^ 2), 2);
    return value;
}
void write32(uint8_t* r, unsigned offset, uint32_t value) {
    std::memcpy(r + offset, &value, 4);
}
void write16(uint8_t* r, unsigned offset, uint16_t value) {
    std::memcpy(r + (offset ^ 2), &value, 2);
}
void vec(uint8_t* r, unsigned offset, float x, float y, float z) {
    const float v[3]{x,y,z};
    std::memcpy(r + offset, v, sizeof(v));
}

constexpr unsigned cache = 0x69f20;
constexpr unsigned cacheStride = 0xc0;
constexpr unsigned frameSize = 98;
// Private IDs resolve only to the two imported entrance clips. They are never
// passed to No Mercy's file or match damage tables.
constexpr unsigned foreignBase = 0x5000;
constexpr unsigned ddpStage = foreignBase + 0x1d11;
constexpr unsigned ddpRing = foreignBase + 0x1d36;
constexpr unsigned kaneRing = 0x43e4, tazzRing = 0x442e;
constexpr unsigned slide = 0x2e4d;
constexpr unsigned kane = unsigned(megamix::Wrestler::Kane);
constexpr unsigned tazz = unsigned(megamix::Wrestler::Tazz);
using Bytes = std::span<const uint8_t>;
unsigned be16(Bytes bytes, unsigned i) {
    return bytes[i] * 256u + bytes[i+1];
}
struct Entrance {
    unsigned phase, tick, player, id, venue;
    unsigned stagePose, walk, finale, duration, step, aisleTicks, stageDuration;
    float stride, lastDepth;
    bool ddp, active, extended;
};
Entrance entrance{};

Bytes motion(uint16_t id) {
    if (id != ddpStage && id != ddpRing) return {};
    if (!entrance.active || !entrance.ddp || !megamix::isDdp(entrance.player)) return {};
    Bytes data = megamix::ddpMotion(id - foreignBase);
    const unsigned frames = id == ddpStage ? 147 : 126;
    if (data.size() != 4 + frameSize*(1+frames/2) || be16(data, 2) != frames) return {};
    return data;
}

constexpr unsigned playerIndex = 0x133b94;
constexpr unsigned playerIDs = 0xa4038;
constexpr unsigned phaseTicks = 0x9ed18;
constexpr unsigned stageMode = 0x1066dc;
constexpr unsigned menuActor = 0x106128;
constexpr unsigned transition = 0xa10d4;
constexpr unsigned introDuration = 0x133c30;
constexpr unsigned multiActor = 0x106370;
constexpr unsigned nameplate = 0x106260;
constexpr unsigned pose = 0x2f2, currentPose = 0x2f4, poseFrame = 0x2f6;
constexpr float rampStart = 2110.f, apron = 350.f;
constexpr unsigned slideTicks = 35;
constexpr unsigned ringWalkTicks = 35;
constexpr unsigned raw = 0;

unsigned actor(const uint8_t* r) {
    const auto ptr = word(r, menuActor);
    return ptr >= 0x80001000 && ptr < 0x807ff000 ? ptr - 0x80000000 : 0;
}
void ringView(uint8_t* r, const recomp_context* ctx, Entrance& e, unsigned o) {
    // The entrance stage and arena are distinct coordinate systems. Switch to
    // the game's loaded arena and resume the same wrestler's walking loop.
    auto args = *ctx;
    args.r4 = 1;
    func_8001E7A4(r, &args);
    args.r4 = e.venue;
    args.r5 = args.r6 = -1;
    func_8011D2F8(r, &args);
    write32(r, 0x106518, 0);

    const unsigned walking = half(r, o + currentPose);
    e.walk = walking >= 0x4468 && walking <= 0x4474 ? walking : 0x4468;
    e.aisleTicks = std::lround((rampStart-apron) / e.stride);
    if (e.ddp && !motion(ddpRing).empty()) e.finale = ddpRing;
    else if (e.id == kane) e.finale = kaneRing;
    else if (e.id == tazz) e.finale = tazzRing;
    else e.finale = e.stagePose;
    if (!e.finale) e.finale = 0x2dde;
    args.r4 = e.finale;
    func_80011A54(r, &args);
    e.duration = std::clamp<unsigned>(args.r2, 30, 300);
    e.aisleTicks += slideTicks + ringWalkTicks;
    e.extended = true;
}
void shot(uint8_t* r, float x, float y, float z, float height, float depth) {
    constexpr float degrees = 57.29577951f;
    vec(r, 0x104478, x, y, z);
    vec(r, 0x104484, degrees*std::atan2(y-height, std::hypot(x,depth-z)),
        degrees*std::atan2(-x,depth-z), 0);
    write32(r, 0x106138, 0); // disable the stage auto-camera
}
}

extern "C" void nm_walk_stop(uint8_t* r) {
    if (entrance.active) nm_megamix_entrance(r, 0, 0, 0, 0, 0);
    entrance = {};
}

extern "C" void nm_walk_begin(uint8_t* r, const recomp_context* ctx) {
    const unsigned state = ctx->r4;
    const unsigned player = word(r, playerIndex);
    if (state < 3 || state > 23 || state%6 < 3 || player >= 4) {
        nm_walk_stop(r);
        return;
    }
    auto& e = entrance;
    if (!e.active || player != e.player) {
        nm_walk_stop(r);
        e.active = true;
        e.player = player;
        e.id = word(r, playerIDs + 4*player);
        e.venue = r[0xbd5a0 ^ 3];
        e.ddp = megamix::isDdp(player);
        e.stride = 4;
        if (e.ddp && e.venue == raw) {
            const auto animation = motion(ddpStage);
            if (!animation.empty()) e.stageDuration = be16(animation, 2);
        }
    }
    unsigned phase = state%6;
    // Cap long establishing shots. Advancing DDP to the video's native
    // completion tick avoids showing the borrowed actor's full-screen tron.
    if (phase == 3 && (e.id == tazz || e.ddp) && !word(r, transition))
        write32(r, introDuration, std::min(word(r, introDuration), 110u));
    if (phase == 4 && e.ddp) write32(r, phaseTicks, 210);
    if (phase == 5 && e.venue == raw && !word(r, multiActor)) {
        const unsigned o = actor(r);
        const unsigned mode = word(r, stageMode);
        if (o && mode == 4) {
            // Match each walk cycle's measured speed on the local stage.
            float depth;
            std::memcpy(&depth, r + o + 0x25c, 4);
            const float dz = e.lastDepth - depth;
            if (dz >= 3 && dz <= 8) e.stride = dz;
            e.lastDepth = depth;
            auto anim = half(r, o + currentPose);
            if (anim >= 0x4300 && anim < 0x4468) e.stagePose = anim;
        }
        if (o && !e.extended && mode == 8 && word(r, phaseTicks) >= 286 && !word(r, transition))
            ringView(r, ctx, e, o);
        if (e.extended) {
            // The stock update can re-enable pieces of the local stage.
            // Keep them out of the arena shot, including its final fade.
            auto args = *ctx;
            args.r4 = 0;
            func_8002173C(r, &args);
            phase = e.step < e.aisleTicks ? 6 : 7;
            // Keep the stock skip input, audio, actor update and fade path live.
            // The lower third uses ticks 256..335. Finish its initial display
            // and hold at the hidden first tick until the normal transition.
            write32(r, phaseTicks, e.step < 49 ? 286+e.step : 256);
            const unsigned finish = e.aisleTicks + e.duration + (e.finale == kaneRing ? 30 : 0);
            if (e.step + 12 >= finish && !word(r, transition)) write32(r, transition, 2);
            ++e.step;
        }
    }
    if (e.phase != phase) {
        e.phase = phase;
        e.tick = 0;
    }
    nm_megamix_entrance(r, player, e.id, phase, e.tick++, e.venue);
}

extern "C" void nm_walk_draw(uint8_t* r) {
    auto& e = entrance;
    if (!e.active || (e.phase != 5 && !e.extended)) return;
    const unsigned o = actor(r);
    if (!o) return;
    const unsigned tick = e.tick-1;
    // DDP pauses on stage for the first Revenge animation, before taking
    // the ramp. The game resumes walking from the held root position.
    if (e.phase == 5 && !word(r, multiActor) && e.stageDuration && tick >= 23 && tick < 23 + e.stageDuration) {
        vec(r, o+0x254, 0, 0, -218);
        write16(r, o+pose, ddpStage);
        write16(r, o+poseFrame, tick-23);
        shot(r, -160.f+(tick-23)*1.6f, 170, -720, 106, -218);
    }
    if (!e.extended) return;
    write32(r, nameplate, 0);
    write32(r, 0x1056e0, -6);
    if (e.phase == 6) {
        const unsigned aisle = e.aisleTicks - slideTicks - ringWalkTicks;
        // This No Mercy floor-to-ring motion carries its own 90 cm rise
        // and 210 cm forward travel. Anchor it at the apron, then resume
        // walking on the mat from its final location.
        if (tick >= aisle) {
            if (tick < aisle + slideTicks) {
                const unsigned f = tick-aisle;
                vec(r, o+0x254, 0, 0, apron);
                write16(r, o+pose, slide);
                write16(r, o+poseFrame, f);
                const float progress = f / float(slideTicks);
                shot(r, 380, 360, -102, 111 + progress*74, 326 - progress*196);
            } else {
                const unsigned f = tick-aisle-slideTicks;
                // Root height blends across the first native pose pair.
                vec(r, o+0x254, 0, std::min(90.f, f*45.f), 140 - f*4.f);
                write16(r, o+pose, e.walk);
                write16(r, o+poseFrame, f);
                shot(r, 380, 360, -102, 185, 130 - f*3.7f);
            }
            return;
        }
        const float z = rampStart - e.stride*tick;
        const float y = std::clamp((z-1520)*160.f/790, 0.f, 160.f);
        vec(r, o+0x254, 0, y, z);
        write16(r, o+pose, e.walk);
        if (z > 1230) shot(r, -160 + (rampStart-z)*0.2f, 210+y, z-520, 110+y, z);
        else if (z > 678) shot(r, 385, y+280, z-174, 110+y, z);
        else shot(r, 30, 520, 42, 110, z);
    } else {
        vec(r, o+0x254, 0, 90, 0);
        write16(r, o+pose, e.finale);
        write16(r, o+poseFrame, std::min(tick, e.duration-1));
        // Pull back as Kane raises his arms, fully framing all four posts
        // before the hand drop at tick 228.
        float zoom = e.finale == kaneRing ? std::clamp((tick-175.f)/50.f, 0.f, 1.f) : 0;
        zoom = zoom*zoom*(3-2*zoom);
        shot(r, (-92.f+tick*0.47f)*(1-zoom), 330+30*zoom, -505-505*zoom, 196+69*zoom, 0);
    }
}

// A Revenge motion is an independent, read-only source for the game's existing
// 98-byte keyframe decoder. The stock decoder still evaluates the joint tracks
// and their intermediate samples. No No Mercy file or move slot is replaced.
extern "C" int nm_motion_resolve(recomp_context* ctx) {
    if (motion(ctx->r5).empty()) return 0;
    ctx->r2 = uint16_t(ctx->r5);
    return 1;
}
extern "C" int nm_motion_header(recomp_context* ctx, unsigned field) {
    auto data = motion(ctx->r4);
    if (data.empty()) return 0;
    if (field == 0) ctx->r2 = be16(data,2);
    else if (field == 1) ctx->f0.fl = 360.f/1024 * (be16(data,0) & 0x3ff);
    else ctx->r2 = be16(data,0) >> 10;
    return 1;
}
extern "C" int nm_motion_status(const uint8_t* r, recomp_context* ctx) {
    unsigned slot = uint16_t(ctx->r4);
    if (slot != 0 || motion(half(r, cache + slot*cacheStride + 4)).empty()) return 0;
    ctx->r2 = 0;
    return 1;
}
extern "C" int nm_motion_frame(uint8_t* r, const recomp_context* ctx, int first) {
    const unsigned slot = uint16_t(ctx->r4);
    if (slot != 0) return 0; // the entrance overlay uses its first model
    const unsigned base = cache + slot*cacheStride;
    const uint16_t id = first ? uint16_t(ctx->r5) : half(r, base+4);
    const auto data = motion(id);
    if (data.empty()) return 0;
    if (first) {
        // Drain the prior motion's queued read before borrowing its buffer.
        write32(r, base+0x14, 0);
        if (r[(base+3)^3]) {
            auto args = *ctx;
            func_80012B24(r, &args);
        }
        write16(r, base+4, id);
    }
    const unsigned current = r[(base+2)^3] & 1;
    const unsigned buffer = word(r, base + 8 + 4*current);
    if (buffer < 0x80000000 || buffer > 0x80800000-frameSize) return 1;
    const unsigned key = first ? 0 : (half(r,base+6)+1)/2;
    const unsigned offset = 4 + frameSize*std::min<unsigned>(key, (data.size()-4)/frameSize-1);
    for (unsigned i = 0; i < frameSize; ++i) r[((buffer-0x80000000)+i)^3] = data[offset+i];
    return 1;
}
