#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <span>
#include "megamix/pyro.h"
#include "megamix/media.h"
#include "megamix/entrance_frame.h"
#include <cstdio>
#include "megamix/registry.h"
#include "megamix/roster.h"
#include "megamix/revenge.h"
#include "megamix/walk.h"
#include "megamix/nitro.h"

extern "C" {
void func_8001E7A4(uint8_t*, recomp_context*);
void func_8002173C(uint8_t*, recomp_context*);
void func_8011D2F8(uint8_t*, recomp_context*);
void func_80013EB0(uint8_t*, recomp_context*);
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
constexpr unsigned lastRootY = 0xa11ac + 0x28;
constexpr unsigned jointStride = 0x7c;
constexpr unsigned frameSize = 98;
// Private IDs resolve only to the two imported entrance clips. They are never
// passed to No Mercy's file or match damage tables.
constexpr unsigned foreignBase = 0x5000;
constexpr unsigned ddpStage = foreignBase + 0x1d11;
constexpr unsigned ddpRing = foreignBase + 0x1d36;
constexpr unsigned kaneRing = 0x43e4, tazzRing = 0x442e;
constexpr unsigned slide = 0x2e4d;
constexpr unsigned walk = 0x4468, tazzWalk = 0x4471, run = 0x4473;
constexpr unsigned kane = unsigned(megamix::Wrestler::Kane);
constexpr unsigned tazz = unsigned(megamix::Wrestler::Tazz);
using Bytes = std::span<const uint8_t>;
unsigned be16(Bytes bytes, unsigned i) {
    return bytes[i] * 256u + bytes[i+1];
}
struct Entrance {
    unsigned phase, tick, player, id, venue;
    unsigned stagePose, walk, finale, duration, step, aisleTicks, stageDuration;
    float stride, lastDepth, groundOffset;
    bool timed, fullscreen, fired;
    bool ddp, nitro, active, extended, titleDone;
    bool followsRamp() const {
        return !nitro && ((id == kane && walk == ::walk) || (id == tazz && walk == tazzWalk));
    }
    bool revengeIntro() const { return nitro && ddp && stageDuration; }
};
Entrance entrance{};

// The Revenge celebration (move 351) is also the diamond taunt on
// Superstar Select. Its animation cache is separate from the entrance.
bool menuPose = false;
// Only DDP can request a private action. Once it is in a pose cache,
// the decoder can still need its bytes after the entrance has ended.
Bytes clipData(uint16_t id) {
    if (!nm_motion_private(id)) return {};
    Bytes data = megamix::ddpMotion(id - foreignBase);
    const unsigned frames = id == ddpStage ? 147 : 126;
    if (data.size() != 4 + frameSize*(1+frames/2) || be16(data, 2) != frames) return {};
    return data;
}
Bytes motion(uint16_t id) {
    if (!(menuPose && id == ddpRing) &&
        (!entrance.active || !entrance.ddp || !megamix::isDdp(entrance.player))) return {};
    return clipData(id);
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
constexpr unsigned stageLead = 23;

// Nitro has the same portal in two coordinate spaces. Bring DDP out on the
// local set, stop for the diamond, then run six full cycles in arena space.
// US Rev 1 0x4473 is the same 18-tick run as 0x2E3F (12 cm/tick at 8010F100)
// and has the same keyframes as Revenge 0xE6E.
constexpr unsigned approachTicks = 200, runCycle = 18;
constexpr float runStride = 12.f;
constexpr float runStart = apron + runStride * 6 * runCycle;
constexpr float diamondZ = runStart - megamix::nitroStageOffset;
float ease(float t) {
    t = std::clamp(t, 0.f, 1.f);
    return t*t*(3.f-2.f*t);
}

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
    e.walk = walking >= walk && walking <= run ? walking : walk;
    if (e.revengeIntro()) {
        e.walk = walk;
        e.stride = runStride;
    }
    // 4468 has about 56 units of heel travel over each planted half-cycle.
    // Moving four per tick makes the boot skate backwards relative to the ramp.
    // Tazz uses the faster 4471. His planted ankle moves about 4.8 units
    // per tick, close to the original local-stage walk speed of five.
    if (e.followsRamp()) e.stride = e.walk==tazzWalk ? 4.8f : 3.f;
    const float start = e.revengeIntro() ? runStart : rampStart;
    e.aisleTicks = std::lround((start-apron) / e.stride);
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

void diamondEntrance(uint8_t* r, unsigned o, unsigned tick, unsigned duration) {
    const unsigned approach = std::min(tick, approachTicks);
    const unsigned poseTick = tick - approach;
    const float z = diamondZ + 4 * float(approachTicks - approach);
    vec(r, o+0x254, 0, 0, z);
    if (tick < approachTicks) {
        write16(r, o+pose, walk);
        write16(r, o+poseFrame, tick % 39);
    } else {
        write16(r, o+pose, ddpStage);
        write16(r, o+poseFrame, std::min(poseTick, duration-1));
    }
    // Front-on reveal, tighten on the approach, then open up for both arms.
    const float opening = 1 - ease((approach - 38.f) / 112.f);
    const float tight = ease(approach / float(approachTicks)) * (1 - ease(poseTick / 52.f));
    shot(r, 0, 138, z - (640 + 135*opening - 310*tight), 114 + 62*opening + 18*tight, z);
}

// The four cross-sections of RAW mesh 0x576 in arena space.
float floorY(float z) {
    if (z <= 1520) return 0;
    if (z <= 1780) return (z - 1520) * 50 / 260;
    if (z <= 2050) return 50 + (z - 1780) * 60 / 270;
    return std::min(160.f, 110 + (z - 2050) * 50 / 260);
}

// Last solved ankles, in the local coordinates of the solo entrance actor.
// Use the lower boot relative to the surface under it. Smooth and bound the
// correction so uninitialised tracks, turns and the slide cannot lift the rig.
float bootOffset(const uint8_t* r, Entrance& e, float z) {
    float clearance = 100.f;
    for (unsigned j : {8u, 15u}) {
        const unsigned xyz = 0xa1130 + jointStride*j + 12;
        const float y = std::bit_cast<float>(word(r, xyz+4));
        const float depth = std::bit_cast<float>(word(r, xyz+8));
        if (y >= 6 && y < 35 && std::abs(depth) < 65)
            clearance = std::min(clearance, y - 12.f + floorY(z) - floorY(z+depth));
    }
    const float target = clearance < 30 ? std::clamp(-clearance, -6.f, 3.f) : 0.f;
    e.groundOffset = std::lerp(e.groundOffset, target, .35f);
    return e.groundOffset * ease((z-apron)/45.f);
}

void aisleShot(uint8_t* r, float y, float z, bool running) {
    // Stay between the guardrails. The former x=385 side shot placed the
    // camera among the flat crowd sections, exposing their edges on cuts.
    // Rise before the camera crosses the top rope at the end of the aisle.
    const float lift = ease((1050-z) / 435.f);
    const float x = 72.f * (2 * ease((rampStart-z) / 1300.f) - 1);
    const float distance = running ? 405.f : 510.f;
    shot(r, x, y + 156 + 335*lift, std::lerp(z-distance, 42.f, lift), y + 110, z);
}

void diamondFinale(uint8_t* r, unsigned tick) {
    // See the turn from ringside, then follow the raised fist into the
    // diamond from inside the ropes so they don't cross the close-up.
    if (tick < 40) {
        const float t = ease(tick / 40.f);
        shot(r, 0, 354 - 72*t, -740 + 210*t, 196, 0);
    } else {
        const float t = ease((tick-40) / 43.f);
        const float angle = (1-t) * 1.85f;
        const float raising = ease((tick-45.f) / 17.f);
        const float lowered = ease((tick-83.f) / 15.f);
        shot(r, 218*std::sin(angle), 159 + 32*t, -218*std::cos(angle),
             217 + 50*raising - 49*lowered, -28);
    }
}
}

// 801075DC and 80107964 anchor three native screen layers to the old
// camera via 800E20C4. On the cut they can be 2300 units behind the new
// lens and fail culling for one frame. Refresh just their translations
// after 800E2388, before the game evaluates the display hierarchy.
extern "C" void nm_walk_camera(uint8_t* r) {
    if (!entrance.extended || word(r,multiActor)) return;
    for (unsigned node : {0x1338e0u, 0x1339c0u, 0x133aa0u}) {
        if (word(r,node)==0x80105900)
            std::memcpy(r+node+0x1c+48, r+0x10449c, 3*sizeof(float));
    }
}

extern "C" void nm_walk_stop(uint8_t* r) {
    if (entrance.active) nm_megamix_entrance(r, 0, 0, 0, 0, 0, nullptr);
    entrance = {};
}

extern "C" void nm_walk_begin(uint8_t* r, const recomp_context* ctx) {
    menuPose = false;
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
        e.nitro = megamix::isNitro();
        e.stride = 4;
        if (e.ddp) {
            const auto animation = motion(ddpStage);
            if (!animation.empty()) e.stageDuration = be16(animation, 2);
        }
    }
    unsigned phase = state%6;
    if (phase == 3 && !word(r, transition)) {
        const unsigned duration = word(r, introDuration);
        if (e.ddp) write32(r, introDuration, std::min(duration, 110u));
        // Tazz's stage blast is at 315. Never trim his original 345 ticks.
        // Keep the extended preview on RAW only, once per intro.
        else if (!e.nitro && e.venue == raw && !word(r, multiActor) && megamix::pyro::extended()) {
            if (e.id == tazz && duration == 345) write32(r, introDuration, 375);
            if (e.id == kane && duration == 125) write32(r, introDuration, 170);
        }
    }
    // The US script owns both the sound and the original light flash at
    // tick 90. Hold it one tick before the event, then let it run once.
    // Only a running local clip opts into the replacement edit. If a file
    // is missing or cannot decode, the stock movie and timing still work.
    if (phase==3 && e.phase==3 && e.id==kane && !e.nitro && e.venue==raw &&
        !word(r, multiActor) && !word(r, transition) && !megamix::pyro::stockOnly()) {
        const int heard = megamix::media::clockTick();
        const auto clock = word(r, phaseTicks);
        if (!e.timed && heard>=0 && clock<=90) e.timed=true;
        if (e.timed && !e.fired) {
            const bool show = heard>=60 && heard<240 && megamix::media::movieReady();
            if (show!=e.fullscreen) {
                megamix::media::select("kane",show,true);
                e.fullscreen=show;
                std::fprintf(stderr, "[megamix] Kane %s at audio tick %d\n",show?"video":"stage",heard);
            }
            if (clock==89 || clock==90) {
                // A stalled audio device must never trap the player here.
                if (heard>=360 || e.tick>=420) {
                    write32(r,phaseTicks,90);
                    e.fired=true;
                    std::fprintf(stderr, "[megamix] Kane fire at audio tick %d\n",heard);
                } else write32(r,phaseTicks,88);
            }
        }
    }
    // Nitro has no screen. Go to the video's native completion tick for
    // every entrant, including an opponent using a stock No Mercy profile.
    if (phase == 4 && (e.ddp || e.nitro || e.timed)) write32(r, phaseTicks, 210);
    if (phase == 5 && (e.venue == raw || e.ddp || e.id == kane || e.id == tazz) && !word(r, multiActor)) {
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
        if (o && !e.extended && !word(r, transition)) {
            const unsigned clock = word(r, phaseTicks);
            if (e.revengeIntro()) {
                // The stock solo script can jump ahead to 256 as soon as
                // walking starts. Latch the end of its lower third once.
                if (clock >= 335) e.titleDone = true;
                if (e.tick >= approachTicks + e.stageDuration) ringView(r, ctx, e, o);
                else if (e.titleDone) write32(r, phaseTicks, 256);
            } else if (mode == 8 && clock >= 286) ringView(r, ctx, e, o);
        }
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
            write32(r, phaseTicks, !e.revengeIntro() && e.step < 49 ? 286+e.step : 256);
            // Leave time for the last jets to cool and the house
            // lights to recover before the native outgoing fade starts.
            const bool fire = !megamix::pyro::stockOnly();
            const unsigned tail = e.finale == kaneRing ? (fire ? 58 : 30) : 0;
            const unsigned finish = e.aisleTicks + e.duration + tail;
            if (e.step + 12 >= finish && !word(r, transition)) write32(r, transition, 2);
            ++e.step;
        }
    }
    if (e.phase != phase) {
        e.phase = phase;
        e.tick = 0;
    }
    const bool slideCut = phase==6 && e.tick+slideTicks+ringWalkTicks==e.aisleTicks;
    const bool poseCut = phase==7 && e.tick==40 && e.nitro && e.finale==ddpRing;
    if ((!e.tick && phase>=5) || slideCut || poseCut)
        ++megamix::layers::cutSerial;
    nm_megamix_entrance(r, player, e.id, phase, e.tick++, e.venue, ctx);
}

// Both the entrance camera and ignition use the pose's own timeline.
// The draw hook can run more than once, so it never dispatches sound.
extern "C" int nm_walk_diamond_frame(const uint8_t* r) {
    const auto& e = entrance;
    if (!e.active || e.phase!=5 || !e.stageDuration || !actor(r) || word(r,multiActor)) return -1;
    const unsigned frame=e.tick-1-(e.revengeIntro() ? approachTicks : stageLead);
    return frame < e.stageDuration ? int(frame) : -1;
}

extern "C" void nm_walk_draw(uint8_t* r) {
    auto& e = entrance;
    if (!e.active) return;
    const unsigned tick = e.tick-1;
    if (e.nitro && e.phase == 3 && (e.ddp || (e.id != kane && e.id != tazz))) {
        // Keep the desk and steps below the lens during the opening pan.
        const float t = ease(tick / 110.f);
        shot(r, -48 + 96*t, 294 - 39*t, -840 + 80*t, 147, 90);
        return;
    }
    if (e.phase != 5 && !e.extended) return;
    const unsigned o = actor(r);
    if (!o) return;
    if (e.phase == 5 && !word(r, multiActor) && e.revengeIntro()) {
        if (e.titleDone) write32(r, nameplate, 0);
        diamondEntrance(r, o, tick, e.stageDuration);
        return;
    }
    // DDP pauses on stage for the first Revenge animation, before taking
    // the ramp. The game resumes walking from the held root position.
    if (const int frame=nm_walk_diamond_frame(r); frame>=0) {
        vec(r, o+0x254, 0, 0, -218);
        write16(r, o+pose, ddpStage);
        write16(r, o+poseFrame, frame);
        shot(r, -160.f+frame*1.6f, 170, -720, 106, -218);
    }
    if (!e.extended) return;
    if (e.revengeIntro() || e.step>49) write32(r, nameplate, 0);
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
                // 80012EF8 saves the blended joints after each tick. Like
                // 80013044, rebase the whole cached skeleton together before
                // 80012F48 mixes it into the first walking sample. A root-
                // only adjustment leaves the torso and limbs in floor space.
                if (!f && half(r, cache+4) == slide) {
                    const float y = std::bit_cast<float>(word(r, lastRootY));
                    if (y > 140 && y < 230) {
                        for (unsigned joint = 0; joint < 19; ++joint) {
                            const unsigned addr = lastRootY + joint*jointStride;
                            const float height = std::bit_cast<float>(word(r, addr));
                            write32(r, addr, std::bit_cast<uint32_t>(height - 90.f));
                        }
                    }
                }
                vec(r, o+0x254, 0, 90, 140 - f*4.f);
                write16(r, o+pose, e.walk);
                write16(r, o+poseFrame, e.walk==tazzWalk ? f%32 : f);
                shot(r, 380, 360, -102, 185, 130 - f*3.7f);
            }
            return;
        }
        const float z = (e.revengeIntro() ? runStart : rampStart) - e.stride*tick;
        const float y = e.nitro ? 0.f : floorY(z);
        vec(r, o+0x254, 0, y + (e.followsRamp() ? bootOffset(r,e,z) : 0), z);
        write16(r, o+pose, e.revengeIntro() ? run : e.walk);
        if (e.revengeIntro()) write16(r, o+poseFrame, tick % runCycle);
        aisleShot(r, y, z, e.revengeIntro());
    } else {
        vec(r, o+0x254, 0, 90, 0);
        write16(r, o+pose, e.finale);
        write16(r, o+poseFrame, std::min(tick, e.duration-1));
        if (e.nitro && e.finale == ddpRing) {
            diamondFinale(r, tick);
            return;
        }
        // Pull back as Kane raises his arms, fully framing all four posts
        // before the hand drop at tick 228.
        const float zoom = e.finale == kaneRing ? ease((tick-175.f)/50.f) : 0;
        shot(r, (-92.f+tick*0.47f)*(1-zoom), 330+30*zoom, -505-505*zoom, 196+69*zoom, 0);
    }
}

// A Revenge motion is an independent, read-only source for the game's existing
// 98-byte keyframe decoder. The stock decoder still evaluates the joint tracks
// and their intermediate samples. No No Mercy file or move slot is replaced.
extern "C" int nm_motion_private(unsigned id) {
    return uint16_t(id) == ddpStage || uint16_t(id) == ddpRing;
}
extern "C" int nm_motion_resolve(const uint8_t* ram, recomp_context* ctx) {
    const unsigned screen = half(ram, 0x457a4);
    const auto actor = word(ram, 0x106128);
    menuPose = (screen == 0x1a || screen == 0x1b) && actor >= 0x80000400u &&
               actor < 0x803ff000u && megamix::roster::imported(word(ram, 0x1064b0));
    // US Rev 1 chooses E3, E4 or E5 at 8011BB4C. Revenge previews
    // the same diamond pose on each turn. Keep the native RNG and idle
    // interval, but never fall through to the template on the other rolls.
    const auto action = uint16_t(ctx->r5);
    if (menuPose && uint32_t(ctx->r4) == actor && action >= 0xe3 && action <= 0xe5 &&
        !motion(ddpRing).empty()) {
        ctx->r2 = ddpRing;
        return 1;
    }
    if (motion(ctx->r5).empty()) return 0;
    ctx->r2 = uint16_t(ctx->r5);
    return 1;
}
extern "C" int nm_motion_header(recomp_context* ctx, unsigned field) {
    if (!nm_motion_private(ctx->r4)) return 0;
    const auto data = clipData(ctx->r4);
    // Even a stale cache entry must never index the cartridge's header table.
    if (data.empty()) {
        if (field == 1) ctx->f0.fl = 0.f;
        else ctx->r2 = 0;
        return 1;
    }
    if (field == 0) ctx->r2 = be16(data,2);
    else if (field == 1) ctx->f0.fl = 360.f/1024 * (be16(data,0) & 0x3ff);
    else ctx->r2 = be16(data,0) >> 10;
    return 1;
}
extern "C" int nm_motion_status(const uint8_t* r, recomp_context* ctx) {
    const unsigned slot = uint16_t(ctx->r4);
    if (slot >= 4 || !nm_motion_private(half(r, cache + slot*cacheStride + 4))) return 0;
    ctx->r2 = 0;
    return 1;
}

namespace {
// The stock decoder alternates two 98-byte keyframe buffers per actor.
// Direct reads share those buffers with the cartridge DMA reader.
void startClip(uint8_t* r, const recomp_context* ctx, unsigned base, uint16_t id) {
    write32(r, base+0x14, 0);
    if (r[(base+3)^3]) {
        auto args = *ctx;
        func_80012B24(r, &args);
    }
    write16(r, base+4, id);
}

void copyKey(uint8_t* r, unsigned base, uint16_t id, Bytes data, unsigned key) {
    const unsigned current = r[(base+2)^3] & 1;
    const unsigned buffer = word(r, base + 8 + 4*current);
    if (buffer < 0x80000000 || buffer > 0x80800000-frameSize) return;
    const unsigned offset = 4 + frameSize*std::min<unsigned>(key, (data.size()-4)/frameSize-1);
    for (unsigned i = 0; i < frameSize; ++i) r[((buffer-0x80000000)+i)^3] = data[offset+i];
    if (menuPose && id == ddpRing) {
        // Frame the turn inside the original preview column. Track the
        // sideways step by 75% in the preview's local root, retaining
        // all of the lean, vertical travel and joint rotations. The low
        // eleven bits are signed magnitude. Leave the ring clip intact.
        const auto root = be16(data, offset + 6);
        write16(r, buffer - 0x80000000u + 6, (root & 0xfc00) | ((root & 0x3ff) / 4));
    }
}
}

// 80012994 seeks to the even key at or before the requested frame.
// A scene can rewind the previous pose while rebinding the same actor.
// 80003BD0 only knows cartridge files and spins on these private IDs.
extern "C" int nm_motion_seek(uint8_t* r, const recomp_context* ctx) {
    const uint16_t id = ctx->r5;
    if (!nm_motion_private(id)) return 0;
    const unsigned slot = uint16_t(ctx->r4);
    const auto data = clipData(id);
    if (slot >= 4 || data.empty()) return 1;
    const unsigned base = cache + slot*cacheStride;
    if (half(r,base+4) != id) {
        auto args = *ctx;
        func_80013EB0(r, &args); // clear the previous action's effects
    }
    startClip(r,ctx,base,id);
    write16(r,base+6,0xffff); // 80012A58 invalidates the decoded frame
    copyKey(r,base,id,data,unsigned(std::max<int>(0,int16_t(ctx->r6))) / 2);
    return 1;
}

extern "C" int nm_motion_frame(uint8_t* r, const recomp_context* ctx, int first) {
    const unsigned slot = uint16_t(ctx->r4);
    if (slot >= 4) return first && nm_motion_private(ctx->r5);
    const unsigned base = cache + slot*cacheStride;
    // Only the stock reader queues DMA. Let it finish any outstanding read.
    if (!first && r[(base+3)^3]) return 0;
    const uint16_t id = first ? uint16_t(ctx->r5) : half(r,base+4);
    if (!nm_motion_private(id)) return 0;
    const auto data = clipData(id);
    if (data.empty()) return 1;
    if (first) startClip(r,ctx,base,id);
    const unsigned key = first ? 0 : (half(r,base+6)+1)/2;
    copyKey(r,base,id,data,key);
    return 1;
}
