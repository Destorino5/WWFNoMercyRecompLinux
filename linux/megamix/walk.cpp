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
#include "megamix/stage_movie.h"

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
constexpr unsigned rock = unsigned(megamix::Wrestler::Rock), hunter = 0x101;
constexpr unsigned rockCorner=0x43cf, hunterStage=0x43b0;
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
    bool timed, fired;
    bool ddp, nitro, active, extended, titleDone, manager;
    bool champ() const { return !ddp && id==rock; }
    bool game() const { return !ddp && id==hunter; }
    unsigned matWalk() const { return champ()?75:35; }
    unsigned approach() const { return nitro?200:55; }
    bool followsRamp() const {
        return !nitro && ((id == kane && walk == ::walk) || (id == tazz && walk == tazzWalk));
    }
    bool revengeIntro() const { return ddp && stageDuration; }
};
Entrance entrance{};

// The Revenge celebration (move 351) is also the diamond taunt on
// Superstar Select. Its animation cache is separate from the entrance.
bool menuPose = false;
// Private actions have no guest file table entries. Once in a pose cache,
// the decoder can still need its bytes after the entrance has ended.
constexpr uint16_t apronWater=0x6e00, applause=0x6e01;
std::vector<uint8_t> apronKeys, clapKeys;
Bytes clipData(uint16_t id) {
    if (id==apronWater) return apronKeys;
    if (id==applause) return clapKeys;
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

constexpr unsigned raw = 0;


// Nitro has the same portal in two coordinate spaces. Bring DDP out on the
// local set, stop for the diamond, then run six full cycles in arena space.
// US Rev 1 0x4473 is the same 18-tick run as 0x2E3F (12 cm/tick at 8010F100)
// and has the same keyframes as Revenge 0xE6E.
constexpr unsigned runCycle = 18;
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
constexpr unsigned cornerTicks=180, mount=24, pivot=16, spray=135, enter=31;
constexpr unsigned apronShow=mount+pivot+spray+pivot+enter;
}

// The game streams consecutive even keys after selecting an action. A
// non-zero first frame on an unmodified action still reads key zero.
// Build two independent, bounded streams from the player's cartridge.
void megamix::prepareEntranceActions(std::span<const uint8_t> rom) {
    if (!apronKeys.empty()) return;
    const auto bottle=reels::localFile(rom,hunterStage);
    const auto hands=reels::localFile(rom,0x43dc);
    if (bottle.size()!=4+119*frameSize || hands.size()!=4+38*frameSize) return;
    auto slice=[](Bytes data,unsigned frames,auto source) {
        std::vector<uint8_t> result{data[0],data[1],uint8_t(frames>>8),uint8_t(frames)};
        for (unsigned n=0;n<=frames/2;++n) {
            auto key=data.subspan(4+frameSize*source(n),frameSize);
            result.insert(result.end(),key.begin(),key.end());
        }
        return result;
    };
    auto clap=slice(hands,apronShow,[](unsigned key) {
        constexpr unsigned beat[]{0,1,2,3,2,1};
        return beat[key%6];
    });
    apronKeys=slice(bottle,spray,[](unsigned key) {return key+37;});
    clapKeys=std::move(clap);
}
namespace {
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
    const float start = e.revengeIntro() && e.nitro ? runStart : rampStart;
    e.aisleTicks = std::lround((start-apron) / e.stride);
    if (e.ddp && !motion(ddpRing).empty()) e.finale = ddpRing;
    else if (e.id == kane) e.finale = kaneRing;
    else if (e.id == tazz) e.finale = tazzRing;
    else if (e.champ()) e.finale = rockCorner;
    else e.finale = e.stagePose;
    if (!e.finale) e.finale = 0x2dde;
    args.r4 = e.finale;
    func_80011A54(r, &args);
    e.duration = std::clamp<unsigned>(args.r2, 30, 300);
    e.aisleTicks += slideTicks + e.matWalk();
    if (e.game()) {
        e.aisleTicks=unsigned((rampStart-620)/4)+cornerTicks;
        e.duration=apronShow;
    }
    e.extended = true;
}
void shot(uint8_t* r, float x, float y, float z, float height, float depth, float targetX=0) {
    constexpr float degrees = 57.29577951f;
    vec(r, 0x104478, x, y, z);
    vec(r, 0x104484, degrees*std::atan2(y-height, std::hypot(targetX-x,depth-z)),
        degrees*std::atan2(targetX-x,depth-z), 0);
    write32(r, 0x106138, 0); // disable the stage auto-camera
}

void diamondEntrance(uint8_t* r, unsigned o, unsigned tick, const Entrance& e) {
    const unsigned approachTicks=e.approach(), duration=e.stageDuration;
    const unsigned approach = std::min(tick, approachTicks);
    const unsigned poseTick = tick - approach;
    const float z = (e.nitro?diamondZ:-218.f) + 4 * float(approachTicks - approach);
    vec(r, o+0x254, 0, 0, z);
    if (tick < approachTicks) {
        write16(r, o+pose, walk);
        write16(r, o+poseFrame, tick % 39);
    } else {
        write16(r, o+pose, ddpStage);
        write16(r, o+poseFrame, std::min(poseTick, duration-1));
    }
    // Front-on reveal, tighten on the approach, then open up for both arms.
    const float opening = 1 - ease(approach / (approachTicks*.8f));
    const float tight = ease(approach / float(approachTicks)) * (1 - ease(poseTick / 52.f));
    shot(r, -100*opening, 138+113*opening, z - (640 + 60*opening - 310*tight),
         114 + (e.nitro?260:175)*opening + 18*tight, z);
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

// Face the direction of travel in the guest's 12-bit yaw convention.
// The position here is the motion origin. Keep the translations in the
// cartridge keys, especially for the climb and the step between the ropes.
void place(uint8_t* r, unsigned o, float x, float y, float z, float yaw, unsigned anim, unsigned frame) {
    // 80012130 reflects the simulation X axis into render space.
    vec(r,o+0x254,-x,y,z);
    write32(r,o+0x260,int(std::round(2048-yaw)) & 4095);
    write16(r,o+pose,anim);
    write16(r,o+poseFrame,frame);
}

void corner(uint8_t* r, unsigned o, unsigned f, bool salute) {
    // Measured in 43CF at the apex, the left ankle is at (-27,101,-36),
    // right at (46,99,-39). Put one on each adjacent middle rope.
    constexpr float x=-210, z=226;
    if (!salute) {
        const float travel=std::min(1.f,f/74.f);
        const float turn=ease(f/10.f);
        const float face=1280*turn+256*ease((f-63.f)/11.f);
        place(r,o,x*travel,90,140+86*travel,face,walk,f%39);
        shot(r, 65-135*travel, 365-55*travel, -285+250*travel, 194, 140+86*travel, x*travel);
    } else {
        place(r,o,x,90,z,1536,rockCorner,f);
        const float rise=ease(f/43.f), drift=ease(f/180.f), drop=ease((f-165.f)/34.f);
        shot(r,-662+107*drift,238+43*drop,316+246*drift,
             203+83*(rise-drop),247,-232);
    }
}

// From the portal looking towards the ring, the left route rounds the
// near post on the floor. End the turn square with the middle of the apron.
// Stephanie follows the same arc on the outside and stays clear of the steps.
void ringside(uint8_t* r,unsigned o,const Entrance& e,unsigned t) {
    const unsigned aisle=e.aisleTicks-cornerTicks;
    const bool walking=e.phase==6;
    const int around=walking ? int(t)-int(aisle) : int(cornerTicks);
    const float level=std::max(0,-around)*4.f+620;
    const float ground=e.nitro ? 0 : floorY(level);
    const float bend=ease((around+31.f)/103.f);
    // Give the steps at the near post room before approaching the apron.
    const float x=-429*bend+65*ease((around-124.f)/54.f);
    const float z=around<0 ? level : std::max(0.f,620.f-around*3.45f);
    if (e.manager) {
        const auto m=o+0x318;
        const float follow=ease((around-6.f)/92.f);
        const float join=ease((around-135.f)/44.f);
        const float mx=-50-396*follow;
        const float mz=walking ? z+130 : 130;
        const float turn=540*std::sin(3.141593f*follow)-575*join;
        if (walking) place(r,m,mx,e.nitro?0:floorY(mz),mz,turn,0x446f,t%36);
        else {
            // The opening arm sweep of 43DC brings both hands together
            // at chest height. Open and close on a twelve-tick beat.
            place(r,m,mx,0,mz,turn,applause,t);
        }
    }
    if (walking) {
        const float turn=575*std::sin(3.141593f*bend)-1024*ease((around-165.f)/14.f);
        place(r,o,x,ground,z,turn,walk,t%39);
        if (around<-65) aisleShot(r,ground,z,false);
        else {
            const float side=ease((around+65.f)/166.f);
            shot(r,-50-730*side,438-218*side,-80+120*side,115,z+25,x);
        }
        return;
    }
    constexpr unsigned spitStart=mount+pivot, leave=spitStart+spray;
    constexpr unsigned through=leave+pivot;
    if (t<mount) place(r,o,-364,0,0,-1024,0x2e51,t);
    else if (t<spitStart) place(r,o,-293,90,0,-1024+2048*ease((t-mount)/float(pivot)),0x2ddf,t-mount);
    else if (t<leave) place(r,o,-293,90,0,1024,apronWater,t-spitStart);
    else if (t<through) place(r,o,-293,90,0,1024-2048*ease((t-leave)/float(pivot)),0x2ddf,t-leave);
    else place(r,o,-293,90,0,-1024,0x2e4f,std::min(t-through,enter-1));
    const float zoom=ease(t/85.f)-ease((t-133.f)/69.f);
    shot(r,-805+164*zoom,152-29*zoom,-243+39*zoom,140+82*zoom,32,-323);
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
    if (!entrance.active || entrance.phase < 3) return;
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
        if (e.ddp) write32(r, introDuration, 240);
        // The Nitro edit goes straight from the last blast (315) to the
        // walkout. Never hold Tazz for the old RAW inspection tail.
        else if (e.id == kane && duration == 125 && megamix::pyro::extended())
            write32(r, introDuration, 170);
    }
    // The native script dispatches fire and sound together at 90. Hold
    // before that dispatch on every set, even when playing audio only.
    if (phase==3 && e.phase==3 && e.id==kane && !word(r, transition) &&
        !megamix::pyro::stockOnly()) {
        const int heard = megamix::media::clockTick();
        const auto clock = word(r, phaseTicks);
        if (!e.timed && heard>=0 && clock<=90) e.timed=true;
        if (!e.fired && (clock==89 || clock==90)) {
            if ((e.timed ? heard>=360 : e.tick>=360) || e.tick>=420) {
                write32(r,phaseTicks,90);
                e.fired=true;
                std::fprintf(stderr, "[megamix] Kane fire at audio tick %d (stage %u)\n",heard,e.tick);
            } else write32(r,phaseTicks,88);
        }
    }
    // Complete the stock movie state without replaying the entrance.
    if (phase == 4) write32(r, phaseTicks, 210);
    if (phase==5 && e.game() && actor(r) && word(r,multiActor)==0xffffffff)
        e.manager = half(r,actor(r)+0x318+0x264)==0x702;
    if (phase == 5 && (e.venue == raw || e.ddp || e.id == kane || e.id == tazz || e.champ() || e.game()) &&
        (!word(r, multiActor) || e.manager)) {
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
                if (e.tick >= e.approach() + e.stageDuration) ringView(r, ctx, e, o);
                else if (e.titleDone) write32(r, phaseTicks, 256);
            } else if (mode == 8 && clock >= 286 && (!e.game() || !apronKeys.empty()))
                ringView(r, ctx, e, o);
            else if (e.game() && !apronKeys.empty() && clock>335) write32(r,phaseTicks,335);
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
    const bool slideCut = phase==6 && !e.game() && e.tick+slideTicks+e.matWalk()==e.aisleTicks;
    const bool poseCut = phase==7 && e.tick==40 && e.nitro && e.finale==ddpRing;
    const bool stageCut = phase==3 && ((e.id==kane && (e.tick==118 || e.tick==235)) || (e.ddp && e.tick==155));
    if ((!e.tick && phase>=5) || stageCut || slideCut || poseCut)
        ++megamix::layers::cutSerial;
    nm_megamix_entrance(r, player, e.id, phase, e.tick++, e.venue, ctx);
}

// Both the entrance camera and ignition use the pose's own timeline.
// The draw hook can run more than once, so it never dispatches sound.
extern "C" int nm_walk_diamond_frame(const uint8_t* r) {
    const auto& e = entrance;
    if (!e.active || e.phase!=5 || !e.stageDuration || !actor(r) || word(r,multiActor)) return -1;
    const unsigned frame=e.tick-1-e.approach();
    return frame < e.stageDuration ? int(frame) : -1;
}

// 43B0 contains the bottle lift, drink and head snap. Keep the water
// on that motion even if the stage walk or lower third varies by venue.
extern "C" int nm_walk_water_frame(const uint8_t* r) {
    const auto& e=entrance;
    if (!e.active || !e.game()) return -1;
    const unsigned o=actor(r);
    if (e.phase==5 && o && half(r,o+currentPose)==hunterStage)
        return half(r,o+poseFrame);
    if (e.phase==7 && e.tick-1>=mount+pivot && e.tick-1<mount+pivot+spray)
        return int(74+e.tick-1-mount-pivot);
    return -1;
}

extern "C" void nm_walk_draw(uint8_t* r) {
    auto& e = entrance;
    if (!e.active) return;
    const unsigned tick = e.tick-1;
    if (e.phase == 3 && e.id == kane && !megamix::pyro::stockOnly()) {
        const float deck = e.nitro ? 0 : 160;
        if (tick < 118) {
            float t = ease(tick / 118.f);
            shot(r, -138 + 180*t, deck+540-235*t, 40+380*t, deck+173, 2380);
        } else if (tick < 235) {
            float t = ease((tick-118)/117.f);
            shot(r, 110-76*t, deck+75+50*t, 1350+230*t, deck+185, 2430);
        } else {
            float t = ease((tick-235)/125.f);
            shot(r, -80+80*t, deck+302-156*t, 870+320*t, deck+176, 2360);
        }
        return;
    }
    if (e.phase==3 && e.ddp) {
        if (tick<155) {
            const float p=ease(tick/155.f);
            shot(r,655-325*p,510-208*p,-585-190*p,180,275,-50+50*p);
        } else {
            float p=ease((tick-155)/85.f), deck=e.nitro?0:150;
            shot(r, 120-120*p, deck+338-75*p, 460+855*p, deck+230, 2460);
        }
        return;
    }
    if (e.nitro && e.phase == 3 && e.id != kane && e.id != tazz) {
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
        diamondEntrance(r, o, tick, e);
        return;
    }
    if (e.phase==5 && e.game() && half(r,o+currentPose)==hunterStage) {
        const float f=half(r,o+poseFrame);
        const float push=ease(f/103.f)-ease((f-152.f)/50.f);
        shot(r,76+92*push,124+44*push,-1050+156*push,123+21*push,-512);
    }
    if (e.phase==5 && e.id==kane && e.nitro && !word(r,multiActor)) {
        const float depth=std::bit_cast<float>(word(r,o+0x25c));
        if (std::isfinite(depth))
            shot(r,64-108*ease(tick/205.f),140,depth-516,114,depth);
    }
    if (!e.extended) return;
    if (e.revengeIntro() || e.step>49) write32(r, nameplate, 0);
    write32(r, 0x1056e0, -6);
    if (e.game()) {
        ringside(r,o,e,tick);
        return;
    }
    if (e.phase == 6) {
        const unsigned aisle = e.aisleTicks - slideTicks - e.matWalk();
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
                if (e.champ()) { corner(r,o,f,false); return; }
                vec(r, o+0x254, 0, 90, 140 - f*4.f);
                write16(r, o+pose, e.walk);
                write16(r, o+poseFrame, e.walk==tazzWalk ? f%32 : f);
                shot(r, 380, 360, -102, 185, 130 - f*3.7f);
            }
            return;
        }
        const float z = (e.revengeIntro() && e.nitro ? runStart : rampStart) - e.stride*tick;
        const float y = e.nitro ? 0.f : floorY(z);
        vec(r, o+0x254, 0, y + (e.followsRamp() ? bootOffset(r,e,z) : 0), z);
        write16(r, o+pose, e.revengeIntro() ? run : e.walk);
        if (e.revengeIntro()) write16(r, o+poseFrame, tick % runCycle);
        aisleShot(r, y, z, e.revengeIntro());
    } else {
        if (e.champ()) { corner(r,o,std::min(tick,e.duration-1),true); return; }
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
    return uint16_t(id)==ddpStage || uint16_t(id)==ddpRing ||
           uint16_t(id)==apronWater || uint16_t(id)==applause;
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
    if (action==apronWater || action==applause) {
        if (!entrance.active || !entrance.game() || entrance.phase!=7 ||
            uint32_t(ctx->r4)!=actor+(action==applause ? 0x318:0) || clipData(action).empty()) return 0;
    } else if (motion(ctx->r5).empty()) return 0;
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
