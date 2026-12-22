#include <algorithm>
#include <array>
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
#include "megamix/cutter.h"
#include "megamix/stage_movie.h"

extern "C" {
void func_8001E7A4(uint8_t*, recomp_context*);
void func_80017568(uint8_t*, recomp_context*);
void func_80021B10(uint8_t*, recomp_context*);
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
constexpr unsigned leftWrist=0x80091cc0 + 9*0xdc;
constexpr unsigned jointStride = 0x7c;
constexpr unsigned frameSize = 98;
// Private IDs select imported tracks or derived clips. They are never
// passed to No Mercy's file or match damage tables.
constexpr unsigned foreignBase = 0x5000;
constexpr unsigned ddpRing = foreignBase + 0x1d36;
constexpr unsigned kaneRing = 0x43e4, tazzRing = 0x442e;
constexpr unsigned rock = unsigned(megamix::Wrestler::Rock), hunter = 0x101;
constexpr unsigned rockCorner=0x43cf, hunterStage=0x43b0;
constexpr unsigned slide = 0x2e4d, climb = 0x2e51, over = 0x2f5c;
constexpr unsigned mount = 24, stepOver = 58, slideTicks = 35;
constexpr unsigned hunterIdle = 0x2dde, managerIdle = 0x2ddf, applause = 0x31d2, clapTicks = 105;
constexpr float apronEdge = 261, climbOrigin = apronEdge + 71;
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
    bool havoc, souled, rafters, holding;
    std::array<unsigned,7> grip;
    bool chair() const { return ddp && megamix::roster::resolve(id)==megamix::Wrestler::LaParka; }
    // 80130690 uses 306D + 7 * grip class. Chair is class zero.
    unsigned gait() const { return chair()?0x306d: ::walk; }
    unsigned period() const { return chair()?25:39; }
    bool prop() const { return havoc || souled; }
    bool ice() const { return ddp && megamix::roster::resolve(id)==megamix::Wrestler::Glacier; }
    unsigned slot() const { return megamix::roster::edition(id); }
    bool gold() const { return ddp && megamix::roster::resolve(id)==megamix::Wrestler::Goldberg; }
    bool booker() const { return ddp && megamix::roster::resolve(id)==megamix::Wrestler::Booker; }
    // Walking is the default. Page's dash after BANG is a scripted exception.
    bool sprint() const { return revengeIntro() && megamix::roster::resolve(id)==megamix::Wrestler::Ddp; }
    unsigned saluteHold() const { return booker() && !megamix::pyro::stockOnly() ? 60 : 0; }
    unsigned stageClip() const { return foreignBase+megamix::roster::imports[slot()].stage; }
    unsigned ringClip() const { return foreignBase+megamix::roster::imports[slot()].salute; }
    bool champ() const { return !ddp && id==rock; }
    bool game() const { return !ddp && id==hunter; }
    bool giant() const { return !ddp && id==kane; }
    unsigned entryTicks() const { return giant() ? mount+stepOver : slideTicks; }
    unsigned matWalk() const { return (champ() || ice())?61:giant()?66:35; }
    unsigned backstage() const {
        return gold() && megamix::backstageReady() && !megamix::pyro::stockOnly() ? megamix::layers::escortTicks : 0;
    }
    unsigned approach() const { return (nitro?200:55)+backstage(); }
    // A stationary beat inside the sparks before the original salute.
    unsigned curtain() const { return gold() && !megamix::pyro::stockOnly()?238:0; }
    bool flat() const { return megamix::flatAisle(venue,nitro); }
    bool followsRamp() const {
        return !flat() && ((id == kane && walk == ::walk) || (id == tazz && walk == tazzWalk));
    }
    bool revengeIntro() const { return ddp && stageDuration; }
};
Entrance entrance{};

// The Revenge celebration (move 351) is also the diamond taunt on
// Superstar Select. Its animation cache is separate from the entrance.
bool menuPose = false;
// Private actions have no guest file table entries. Once in a pose cache,
// the decoder can still need its bytes after the entrance has ended.
constexpr uint16_t apronWater=0x6e00;
std::vector<uint8_t> apronKeys;
Bytes clipData(uint16_t id) {
    if (id==apronWater) return apronKeys;
    if (megamix::cutter::track(id)) return megamix::ddpMotion(megamix::cutter::source(id));
    if (!nm_motion_private(id)) return {};
    Bytes data = megamix::ddpMotion(id - foreignBase);
    if (data.size()<4 || !be16(data,2) || data.size()!=4+frameSize*(1+be16(data,2)/2)) return {};
    return data;
}
Bytes motion(uint16_t id) {
    if (!menuPose &&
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
// 43CF includes the dismount. Move back across the diagonal before
// starting Glacier's Revenge celebration, two strikes and his ring pose.
using megamix::pyro::iceCorner, megamix::pyro::iceCentre, megamix::pyro::iceStrike,
      megamix::pyro::iceSecond, megamix::pyro::iceSalute, megamix::pyro::iceEnd;
constexpr unsigned cornerTicks=265, pivot=23, spray=135, enter=31;
constexpr unsigned apronShow=mount+pivot+spray+pivot+enter;
}

// The game streams consecutive even keys after selecting an action. A
// non-zero first frame on an unmodified action still reads key zero.
// Start the apron action with the bottle raise, after the stage bow.
void megamix::prepareEntranceActions(std::span<const uint8_t> rom) {
    if (!apronKeys.empty()) return;
    const auto bottle=reels::localFile(rom,hunterStage);
    if (bottle.size()!=4+119*frameSize) return;
    constexpr unsigned start=4+37*frameSize, length=(spray/2+1)*frameSize;
    apronKeys={bottle[0],bottle[1],0,uint8_t(spray)};
    apronKeys.insert(apronKeys.end(),bottle.begin()+start,bottle.begin()+start+length);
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
        std::fprintf(stderr,"[megamix] Walkout %x, approach %u, curtain %u, total %u, exit %u\n",e.id,e.approach(),e.curtain(),e.stageDuration,e.tick);
        e.walk = e.gait();
        e.stride = e.sprint() ? runStride : 3.f;
    }
    // 4468 has about 56 units of heel travel over each planted half-cycle.
    // Moving four per tick makes the boot skate backwards relative to the ramp.
    // Tazz uses the faster 4471. His planted ankle moves about 4.8 units
    // per tick, close to the original local-stage walk speed of five.
    if (e.followsRamp()) e.stride = e.walk==tazzWalk ? 4.8f : 3.f;
    const float start = e.revengeIntro() && e.nitro ? runStart : rampStart;
    e.aisleTicks = std::lround((start-(e.giant()?climbOrigin:apron)) / e.stride);
    if (e.ddp && !motion(e.ringClip()).empty()) e.finale = e.ringClip();
    else if (e.id == kane) e.finale = kaneRing;
    else if (e.id == tazz) e.finale = tazzRing;
    else if (e.champ()) e.finale = rockCorner;
    else e.finale = e.stagePose;
    if (!e.finale) e.finale = 0x2dde;
    args.r4 = e.finale;
    func_80011A54(r, &args);
    e.duration = e.ice() ? iceEnd : std::clamp<unsigned>(args.r2, 30, 300);
    e.aisleTicks += e.entryTicks() + e.matWalk();
    if (e.rafters) e.aisleTicks=168;
    if (e.game()) {
        e.aisleTicks=unsigned((rampStart-430)/4)+cornerTicks;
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

// The Havoc mask spans x=+-135 and its chin reaches z=32. Keep
// the lane clear until the shoulders have passed the face, then
// merge towards the centre of the aisle. The head stays solid in view.
constexpr float turnStart=-8.f, turnEnd=-212.f;
float lane(float z, float width) { return width*ease((z-turnEnd)/(turnStart-turnEnd)); }

// Parameterise the bend by distance, keeping the same walkout length
// and music cues. Uniform depth steps nearly double the boot speed at
// the tightest point. Both straight sections join the bend tangentially.
float stageDepth(unsigned tick, unsigned duration, bool souled) {
    constexpr float start=146.f;
    constexpr int samples=64;
    constexpr float dz=(turnStart-turnEnd)/samples;
    static constexpr auto width=[](bool big) {return big ? 247.f : 199.f;};
    static const auto measure=[](float w) {
        std::array<float,samples+1> d{};
        for (int i=1;i<=samples;i++) {
            float z=turnStart-i*dz;
            d[i]=d[i-1]+std::hypot(dz,lane(z,w)-lane(z+dz,w));
        }
        return d;
    };
    static const auto maskArc=measure(width(false)), screenArc=measure(width(true));
    const auto& arc=souled ? screenArc : maskArc;
    const float total=start-turnStart+arc.back()+turnEnd-diamondZ;
    const float path=total*(float(tick)/duration)-(start-turnStart);
    if (path<=0) return turnStart-path;
    if (path>=arc.back()) return turnEnd-(path-arc.back());
    auto end=std::lower_bound(arc.begin()+1,arc.end(),path);
    const float fraction=(path-end[-1])/(*end-end[-1]);
    return turnStart-dz*(float(end-arc.begin()-1)+fraction);
}

void diamondEntrance(uint8_t* r, unsigned o, unsigned tick, const Entrance& e) {
    if (tick<e.backstage()) {
        megamix::layers::corridorFrame=int(tick);
        const auto pos=megamix::layers::hallway(tick);
        vec(r,o+0x254,-pos.x,0,pos.z);
        write32(r,o+0x260,int(std::round(2048+651.89865f*pos.turn)));
        write16(r,o+pose,walk);
        write16(r,o+poseFrame,tick%39);
        // Start opposite the open door. Dolly round to the aisle as the
        // guards join him, then track backwards towards the Arena sign.
        const float arc=ease((tick-18.f)/73.f);
        const float push=ease((tick-132.f)/62.f);
        shot(r,169-172*arc,134-22*arc+24*push,pos.z-12-372*arc+125*push,
             106+24*push,pos.z,-180*(1-arc));
        return;
    }
    tick-=e.backstage();
    const unsigned approachTicks=e.approach()-e.backstage(), duration=e.stageDuration;
    const unsigned approach = std::min(tick, approachTicks);
    const unsigned poseTick = tick - approach;
    const auto hold=e.curtain();
    const float z = e.prop() ? stageDepth(approach,approachTicks,e.souled) :
        (e.nitro?diamondZ:-218.f) + 4 * float(approachTicks - approach);
    const float width=e.souled?247.f:199.f;
    const float x=e.prop() ? lane(z,width) : 0;
    vec(r, o+0x254, x, 0, z);
    // The renderer reflects the actor's X coordinate and negates the guest yaw.
    const float slope=e.prop()?(lane(z+2,width)-lane(z-2,width))*.25f:0.f;
    write32(r,o+0x260,int(2048+652.f*std::atan(slope)) & 4095);
    if (tick < approachTicks) {
        write16(r, o+pose, e.gait());
        write16(r, o+poseFrame, tick % e.period());
    } else if (poseTick<hold || e.chair()) {
        write16(r, o+pose, hunterIdle);
        write16(r, o+poseFrame, poseTick%39);
    } else {
        write16(r, o+pose, e.stageClip());
        // Revenge 1D15 has a second breath in keys 32..44. Ease through
        // those shoulders, wrists and head in both directions while the
        // columns burn. Keep the initial lift and the recovery at full pace.
        const unsigned extra=e.saluteHold();
        unsigned key=poseTick-hold;
        if (extra && key>=32) {
            if (key>=44+extra) key-=extra;
            else {
                const float t=(key-32)/float(12+extra);
                key=unsigned(std::lround(38.f-6.f*std::cos(3*3.14159265f*t)));
            }
        }
        write16(r, o+poseFrame, std::min(key,duration-hold-extra-1));
    }
    // Front-on reveal, tighten on the approach, then open up for both arms.
    const float opening = 1 - ease(approach / (approachTicks*.8f));
    const float tight = ease(approach / float(approachTicks)) * (1 - ease(poseTick / (e.booker()?37.f:52.f)));
    if (e.chair() && poseTick>0) {
        const float strum=ease((poseTick-20.f)/24);
        shot(r,48-106*ease(poseTick/126.f),159+17*strum,z-467+106*strum,157-37*strum,z);
        return;
    }
    if (e.gold() && poseTick>0) {
        // Watch the paired jets close over the shoulders. Swing round
        // for the breath, then leave enough room to see the salute.
        float close=ease((float(poseTick)-hold+60)/60.f)*(1-ease((float(poseTick)-hold-59)/42.f));
        float full=ease(poseTick/38.f);
        float distance=330+200*full-319*close;
        float orbit=1.01f*close+.16f*std::sin(.022f*poseTick)*full;
        shot(r,distance*std::sin(orbit),138+16*close,z-distance*std::cos(orbit),132-24*full+45*close,z);
        return;
    }
    if (e.prop()) {
        // Keep the lens inside the rail line while the walker is behind
        // the barricade. Track across the opening and down the aisle.
        const float bend=ease((z+220)/290);
        const float pull=640+92*opening-310*tight;
        // Give all four screens a shared establishing shot as the
        // entrant clears the sign, then move in for the stage taunt.
        const float reveal=megamix::isStarrcade() ? ease(approach/67.f)*(1-ease((approach-104.f)/72.f)) : 0;
        const float lens=std::lerp(z-pull,-263.f,bend)-reveal*1080;
        shot(r,-x*.62f,158+52*bend+180*reveal,lens,111+16*tight+44*reveal,z,-x*(.94f-.78f*reveal));
        return;
    }
    // The beach skyline is lower than the Nitro truss. Frame the hut
    // and the walker's first steps together from the boardwalk.
    const float lift=megamix::isBash()?54.f:e.nitro?260.f:175.f;
    shot(r, -100*opening, 138+113*opening, z - (640 + 60*opening - 310*tight),
         114 + lift*opening + 18*tight, z, x*.62f);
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

void aisleShot(uint8_t* r, float y, float z, bool running, bool panorama=false) {
    // Stay between the guardrails. The former x=385 side shot placed the
    // camera among the flat crowd sections, exposing their edges on cuts.
    // Rise before the camera crosses the top rope at the end of the aisle.
    const float lift = ease((1050-z) / 435.f);
    const bool centre = entrance.game() || entrance.champ() || entrance.giant();
    const float x = centre ? 0.f : 72.f * (2 * ease((rampStart-z) / 1300.f) - 1);
    const float distance = running ? 405.f : centre ? 444.f : 510.f;
    // Widen by moving up and back over the centre line. A lateral
    // crane through the sprite bleachers puts signs across the aisle.
    // Preserve a view over the apron until the cut to the entry action.
    const float wide=panorama ? ease((1580-z)/640)*(1-ease((790-z)/440)) : 0.f;
    const float salute=entrance.chair()?ease((z-1240)/122)*(1-ease((z-1520)/120)):0;
    shot(r,x+wide*105,y+156+335*lift+wide*432+38*salute,
         std::lerp(z-distance-144*salute,42.f,lift)-wide*490,y+110+wide*85+35*salute,z-320*wide);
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

// The floor and the apron have different motion origins. Rebase the
// entire previous sample once, before the stock five-tick crossfade.
// The native solver already cancels horizontal travel on a change of clip.
void rebase(uint8_t* r, unsigned action) {
    if (half(r,cache+4)!=action) return;
    const float y=std::bit_cast<float>(word(r,lastRootY));
    if (!(y>140 && y<230)) return;
    for (unsigned j=0;j<19;++j) {
        const unsigned addr=lastRootY+j*jointStride;
        const float h=std::bit_cast<float>(word(r,addr));
        write32(r,addr,std::bit_cast<uint32_t>(h-90));
    }
}

void giantEntry(uint8_t* r,unsigned o,unsigned f) {
    // 8011EC34 selects 2F5C for the tall entry style. Both hands lower
    // the rope before the legs cross. Keep both keys' own root travel.
    if (f<mount) place(r,o,0,0,climbOrigin,0,climb,f);
    else if (f<mount+stepOver) {
        if (f==mount) rebase(r,climb);
        place(r,o,0,90,apronEdge,0,over,f-mount);
    } else {
        const unsigned w=f-mount-stepOver;
        const float turn=ease(w/23.f);
        // The left foot has just landed forward. Join the matching
        // half-cycle rather than crossing both feet on the next key.
        place(r,o,-20*(1-turn),90,198-3*w,0,walk,(w+24)%39);
    }
    const float pan=ease(f/float(mount+stepOver)), home=ease((f-80.f)/68.f);
    shot(r,206-96*home,248+40*pan+42*home,-163-261*home,
         98+87*ease(f/24.f),301-95*pan-206*home);
}

void corner(uint8_t* r, unsigned o, unsigned f, bool salute) {
    // The corner posts are at 270 but the rope planes are at 230.
    // At 135 degrees the right ankle reaches the X plane first, the
    // left reaches Z second. Follow the transfer of weight during 43CF.
    if (!salute) {
        const float travel=std::min(1.f,f/60.f);
        const float face=1112*ease(f/10.f)+424*ease((f-48.f)/12.f);
        place(r,o,-154*travel,90,140+27*travel,face,walk,f%39);
        shot(r,65-135*travel,365-55*travel,-285+250*travel,194,140+27*travel,-154*travel);
        return;
    }
    // 43CF raises the second boot on frames 19..26. The earlier forward
    // surge put its shin across the rope before the sole was high enough.
    // Hold back until the ankle clears 175, then take the weight on it.
    // World-space samples of both boot meshes place their lower edges
    // 79..82 units above the origin on the salute. They sit deeper than
    // a walking boot. Lift with the planted foot, then transfer the load.
    const float up=ease((f-20.f)/25.f), down=ease((f-175.f)/25.f);
    // His weight shifts to the foot on side 0 as he breathes in.
    const float lean=ease((f-85.f)/56.f)-ease((f-162.f)/22.f);
    const float x=-154-7*up+5*down+3*lean+5*(ease((f-7.f)/8.f)-ease((f-16.f)/5.f));
    const float z=167+20*ease((f-19.f)/12.f)-9*ease((f-31.f)/13.f)+
                  2*ease((f-120.f)/48.f)-19*down;
    const float y=90+9*ease((f-10.f)/12.f)-4*up-5*down;
    place(r,o,x,y,z,1536,rockCorner,f);
    // Keep the near post out of the silhouette during the climb.
    const float rise=ease(f/43.f), drift=ease(f/180.f), drop=ease((f-165.f)/34.f);
    shot(r,-710+48*drift,238+34*drop,72+187*drift,191+71*(rise-drop),205,-199);
}

struct Mark { float x,z,yaw; };
// Arc length in game units, with a common tangent where each straight
// meets a bend. The first bend starts between the rails. The second
// clears the outside of the steps. Only the wrestler takes the last
// bend into the climb. Neither walker has to stop to change direction.
constexpr float quarter = 1.57079632679f;
constexpr float firstArc = 112*quarter, across = 432-112-89;
constexpr float pastSteps = firstArc+across+89*quarter;
constexpr float routeLength = pastSteps + 341-100 + 100*quarter;
constexpr int startBend = -28;
constexpr int managerStop = 28+startBend+int((pastSteps+341-119)*
                                            (int(cornerTicks)-startBend)/routeLength+0.5f);
Mark route(int f,bool manager) {
    if (f<startBend)
        return {manager ? -56*ease((startBend-f)/80.f) : 0.f,430-4.f*f,0};
    float d=routeLength*(f-startBend)/float(int(cornerTicks)-startBend);
    if (d<firstArc) {
        float a=d/112;
        return {-112*(1-std::cos(a)),542-112*std::sin(a),1024*a/quarter};
    }
    d-=firstArc;
    if (d<across) return {-112-d,430,1024};
    d-=across;
    if (d<89*quarter) {
        float a=d/89;
        return {-343-89*std::sin(a),341+89*std::cos(a),1024*(1-a/quarter)};
    }
    d-=89*quarter;
    if (manager) return {-432,std::max(119.f,341-d),1024*ease((d-161)/61)};
    if (d<241) return {-432,341-d,0};
    if (f>=int(cornerTicks)) return {-climbOrigin,0,-1024};
    float a=(d-241)/100;
    return {-climbOrigin-100*std::cos(a),100-100*std::sin(a),-1024*a/quarter};
}

void ringside(uint8_t* r,unsigned o,const Entrance& e,unsigned t) {
    const bool walking=e.phase==6;
    const int f=walking ? int(t)-int(e.aisleTicks-cornerTicks) : int(cornerTicks);
    const auto [x,z,yaw]=route(f,false);
    const float ground=e.flat() ? 0 : floorY(z);
    if (e.manager) {
        const auto [mx,mz,turn]=route(f-28,true);
        const auto m=o+0x318;
        // One full native applause action facing the crowd. Let the
        // hands settle and turn back towards the ring after the spit.
        if (walking && f<managerStop)
            place(r,m,mx,e.flat()?0:floorY(mz),mz,turn,0x446f,t%36);
        else if (!walking && t>=mount && t<mount+clapTicks)
            place(r,m,mx,0,mz,turn,applause,t-mount);
        else {
            const float look=walking?0:ease((float(t)-mount-clapTicks-22)/23);
            const unsigned idle=walking ? f-managerStop :
                t<mount ? t+cornerTicks-managerStop : t-mount-clapTicks;
            place(r,m,mx,0,mz,turn-2048*look,managerIdle,idle%39);
        }
    }
    if (walking) {
        place(r,o,x,ground,z,yaw,walk,(t+39+24-e.aisleTicks%39)%39);
        if (f<-65) aisleShot(r,ground,z,false);
        else {
            // Track from above the empty ring until the party is past
            // the steps. Never run the lens through the corner crowd.
            const float turn=ease((f+65.f)/180.f);
            const float round=ease((f-116.f)/104.f);
            shot(r,-108*round,491-99*turn,42-115*turn,112,z+33,x);
        }
        return;
    }
    constexpr unsigned spitStart=mount+pivot, leave=spitStart+spray;
    constexpr unsigned through=leave+pivot;
    if (t<mount) place(r,o,-climbOrigin,0,0,-1024,climb,t);
    else if (t<spitStart) {
        if (t==mount) rebase(r,climb);
        place(r,o,-apronEdge,90,0,-1024+2048*ease((t-mount)/float(pivot)),hunterIdle,t-mount);
    } else if (t<leave) place(r,o,-apronEdge,90,0,1024,apronWater,t-spitStart);
    else if (t<through) place(r,o,-apronEdge,90,0,1024-2048*ease((t-leave)/float(pivot)),hunterIdle,t-leave);
    else place(r,o,-apronEdge,90,0,-1024,0x2e4f,std::min(t-through,enter-1));
    const float zoom=ease(t/85.f)-ease((t-145.f)/69.f);
    shot(r,-865+50*zoom,181+12*zoom,-260+45*zoom,145+55*zoom,50,-330);
}

// The entrance overlay does not run the match's spring integrator.
// Feed the near side of the native rope builder the displacement of
// Kane's hands on 2F5C. Restore the inputs before returning to the game.
void ropeContact(uint8_t* r, const recomp_context* ctx, int f) {
    if (f<0 || f>int(stepOver)) return;
    constexpr unsigned control=0x84414;
    const unsigned vertices=word(r,0x8400c);
    if ((vertices&7) || vertices<0x80000400 || vertices>0x80800000-84*16) return;
    const float press=ease(f/10.f)-ease((f-43.f)/14.f);
    uint8_t saved[120];
    std::memcpy(saved,r+control,sizeof saved);
    for (unsigned rope=0;rope<3;++rope)
        vec(r,control+rope*40,0,-press*(rope==2?29.f:rope==1?11.f:3.f),0);
    auto args=*ctx;
    args.r4=vertices;
    args.r5=0;
    func_80021B10(r,&args);
    std::memcpy(r+control,saved,sizeof saved);
}

// With both boots on the middle strand, leaving the top strand rigid
// passes it through the shins. Rebuild from rest before bending, so
// repeated draws cannot accumulate displacement. Sides 0 and 3 share
// the near left post. Each has seven stations of three four-vertex rings.
void bendCorner(uint8_t* r,unsigned side,unsigned ptr,unsigned frame) {
    const float t=float(frame);
    const float weight = side ? ease((t-9)/12)-ease((t-182)/18)
                              : ease((t-15)/11)-ease((t-177)/16);
    if (weight<=0) return;
    // Project contact back to the nearest free station. Both end
    // anchors stay fixed and the tension tapers towards the far post.
    for (unsigned station=1;station<=5;++station) {
        const float load=weight*(side ? station : 6-station)/5.f;
        // Match the boot as the raised shoulder shifts his weight.
        const float sag=side ? 3*(1-ease((t-84)/32)) : 3;
        const unsigned start=ptr-0x80000000u+station*12*16;
        for (unsigned v=0;v<4;++v) {
            const auto middle=start+(4+v)*16+2, top=start+(8+v)*16+4;
            write16(r,middle,half(r,middle)-std::lround(sag*load));
            write16(r,top,half(r,top)+std::lround((side?31:27)*load));
        }
    }
}

void cornerContact(uint8_t* r,const recomp_context* ctx,unsigned frame) {
    for (unsigned side : {0u,3u}) {
        const unsigned ptr=word(r,0x8400c+220*side);
        if ((ptr&7) || ptr<0x80000400 || ptr>0x80800000-84*16) continue;
        auto args=*ctx;
        args.r4=ptr;
        args.r5=side;
        func_80021B10(r,&args);
        bendCorner(r,side,ptr,frame);
    }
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

// The native physics pass can rebuild the mesh a second time before
// submission. Apply contact to that fresh mesh as well, never to an
// already deformed copy. Do not change the simulation spring state.
extern "C" void nm_walk_rope_built(uint8_t* r,unsigned side) {
    const auto& e=entrance;
    if (!e.active || e.phase!=7 || !(e.champ() || (e.ice() && e.tick<=iceCorner)) || (side!=0 && side!=3)) return;
    const unsigned ptr=word(r,0x8400c+220*side);
    if (!(ptr&7) && ptr>=0x80000400 && ptr<=0x80800000-84*16)
        bendCorner(r,side,ptr,e.tick ? e.tick-1 : 0);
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

// After 800126DC has integrated the original foot motion, only change
// the render root. The script uses the unprojected actor to hit its
// waypoints. Projecting the actor itself can make it circle a waypoint.
extern "C" void nm_walk_stage_root(uint8_t* r,unsigned pos,unsigned root,unsigned angle) {
    const auto& e=entrance;
    if (!e.active || !e.prop() || e.phase!=5 || (e.revengeIntro() && !word(r,multiActor))) return;
    const auto o=actor(r);
    if (!o) return;
    const bool partner=pos==o+0x318+0x254 && word(r,multiActor);
    if (pos!=o+0x254 && !partner) return;
    const float x=std::bit_cast<float>(word(r,pos));
    const float z=std::bit_cast<float>(word(r,pos+8));
    const float yaw=std::bit_cast<float>(word(r,angle));
    if (!std::isfinite(x) || !std::isfinite(z) || !std::isfinite(yaw) || z<=-512.f) return;
    // Stock entries start at -128 on the RAW set. Extend the route
    // behind the mask, converging before the downstage pyro marks.
    const float depth=z+242.f*ease((z+512.f)/384.f);
    const float width=e.souled?247.f:199.f;
    const float offset=(partner?-width:width)-x;
    const float side=x+lane(depth,width)*offset/width;
    const float slope=offset*(lane(depth+2,width)-lane(depth-2,width))/(4.f*width);
    write32(r,root,std::bit_cast<unsigned>(-side));
    write32(r,root+8,std::bit_cast<unsigned>(depth));
    write32(r,angle,std::bit_cast<unsigned>(yaw-57.29578f*std::atan(slope)));
}

extern "C" void nm_walk_stop(uint8_t* r, const recomp_context* ctx) {
    // A skip can bypass the unweighted frames at the end of the climb.
    if (entrance.active && (entrance.champ() || entrance.ice()) && entrance.phase==7)
        cornerContact(r,ctx,0);
    if (entrance.active) nm_megamix_entrance(r, 0, 0, 0, 0, 0, nullptr);
    megamix::layers::corridorFrame=-1;
    megamix::layers::cableFrame=-1;
    megamix::layers::corridor=false;
    if (entrance.holding && word(r,0x84630)==leftWrist) {
        write32(r,0x84630,0x80092b5c);
        for (unsigned i=0;i<entrance.grip.size();i++)
            write32(r,0xa9c74+i*4,entrance.grip[i]);
    }
    entrance = {};
    megamix::media::themeLevel.store(128,std::memory_order_relaxed);
}

extern "C" void nm_walk_begin(uint8_t* r, const recomp_context* ctx) {
    menuPose = false;
    const unsigned state = ctx->r4;
    const unsigned player = word(r, playerIndex);
    if (state < 3 || state > 23 || state%6 < 3 || player >= 4) {
        nm_walk_stop(r,ctx);
        return;
    }
    auto& e = entrance;
    if (!e.active || player != e.player) {
        nm_walk_stop(r,ctx);
        e.active = true;
        e.player = player;
        e.id = word(r, playerIDs + 4*player);
        e.venue = r[0xbd5a0 ^ 3];
        e.ddp = megamix::isDdp(player);
        e.nitro = megamix::isNitro();
        e.havoc = megamix::isHavoc();
        e.souled = megamix::isSouledOut() || megamix::isStarrcade();
        e.stride = 4;
        if (e.ddp) {
            e.rafters=megamix::roster::resolve(e.id)==megamix::Wrestler::Sting &&
                      (word(r,0xa8958+4*player)&1) && !word(r,multiActor);
            const auto animation = motion(e.stageClip());
            if (!animation.empty()) e.stageDuration = be16(animation, 2)+e.curtain()+e.saluteHold();
        }
    }
    unsigned phase = state%6;
    if (phase == 3 && !word(r, transition)) {
        const unsigned duration = word(r, introDuration);
        // The escort replaces the old ring pan. Let the game complete
        // its fade and initialise the solo actor and audio as usual.
        if (e.gold() && !word(r,multiActor) && !megamix::pyro::stockOnly())
            write32(r, introDuration, 0);
        else if (e.ddp) write32(r, introDuration, e.ice()?252:e.gold()?216:e.slot()?96:240);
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
                if (e.tick >= (e.rafters ? 106 : e.approach() + e.stageDuration)) ringView(r, ctx, e, o);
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
            if ((e.champ() || (e.ice() && e.step<=e.aisleTicks+iceCorner)) && phase==7) cornerContact(r,ctx,e.step-e.aisleTicks);
            if (e.giant() && phase==6) {
                const int f=int(e.step)-int(e.aisleTicks-e.matWalk()-stepOver);
                ropeContact(r,ctx,f);
            }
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
    // In the stock Dudley entrance the crowd follows the last explosion
    // by several seconds. Here it overlaps the fire. Ride the backing
    // track down for the attack and recover as Booker lowers his arms.
    if (e.booker()) {
        const float f=float(e.tick)-e.approach();
        const float depth=phase==5 && !word(r,transition) && !word(r,multiActor)
            ? ease((f-21)/8)*(1-ease((f-78)/34)) : 0;
        megamix::media::themeLevel.store(128-unsigned(92*depth),std::memory_order_relaxed);
    }
    if (e.revengeIntro() && !word(r,transition) && !word(r,multiActor)) {
        // A private motion has no host sound record. Dispatch once in the
        // 30 Hz update so the extra pose draws never replay a crowd cue.
        using megamix::Wrestler;
        const auto who=megamix::roster::resolve(e.id);
        const unsigned pop=who==Wrestler::Jericho98?0x4f:who==Wrestler::Benoit?0x48:0x47;
        unsigned reaction=0;
        // The previous swell overlapped the ignition at pose key
        // 23. Queue the longer arena roar on the raised-arm hold instead.
        const unsigned mark=e.booker()?30:e.gold()?25:e.sprint()?77:
            std::min(48u,(e.stageDuration-e.curtain())*2/5);
        if (e.rafters && phase==6 && e.tick==23) reaction=0x47;
        if (!e.rafters && phase==5 && e.tick==e.approach()+e.curtain()+mark) reaction=e.booker()?0x48:pop;
        if (phase==7 && e.finale==e.ringClip()) {
            if (e.ice()) {
                if (e.tick==72 || e.tick==iceSalute+31) reaction=0x47;
                if (e.tick==iceStrike+14 || e.tick==iceSecond+14) reaction=0x49;
            } else if (e.tick==(e.gold()?25u:10u)) reaction=pop;
            else if (who==Wrestler::Ddp && e.tick==88) reaction=0x48;
        }
        if (reaction) {
            auto args=*ctx;
            args.r4=reaction;
            func_80017568(r,&args);
        }
    }
    const bool slideCut = phase==6 && !e.rafters && !e.game() && e.tick+e.entryTicks()+e.matWalk()==e.aisleTicks;
    const bool poseCut = phase==7 && e.tick==40 && e.nitro && e.finale==ddpRing;
    const bool iceCut=e.ice() && ((phase==6 && e.tick+e.entryTicks()+e.matWalk()==e.aisleTicks) ||
        (phase==7 && (e.tick==iceCorner || e.tick==iceCentre)));
    const bool stageCut = phase==3 && ((e.id==kane && (e.tick==118 || e.tick==235)) || (e.ddp && e.tick==155));
    const bool doorCut=phase==5 && e.backstage() && e.tick==e.backstage();
    if (doorCut || (!e.tick && phase>=5) || stageCut || slideCut || poseCut || iceCut)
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
extern "C" int nm_walk_snow_frame() {
    const auto& e=entrance;
    if (!e.active || !e.ice() || !e.extended) return -1;
    // Two seconds before the wide shot. One clock through both camera
    // spaces and the entire routine. The original skip path clears it.
    const int start=int(e.aisleTicks)-int(e.entryTicks()+e.matWalk())-331;
    return std::max(-1,int(e.step)-1-start);
}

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

// The solo script resets the title after solving the actor pose. Set
// its native counter at the title pass so the empty stage can introduce
// Sting exactly once. Keep the fades, shorten the hold before the cut.
extern "C" void nm_walk_title(uint8_t* r) {
    const auto& e=entrance;
    if (!e.active || !e.rafters || !e.tick || e.phase<5 || word(r,multiActor)) return;
    const auto tick=e.tick-1;
    write32(r,nameplate,e.phase==5 && tick<106 ? ((e.player<<8)|(tick<77 ? tick+1 : tick+39)) : 0);
}

extern "C" void nm_walk_draw(uint8_t* r) {
    auto& e = entrance;
    megamix::layers::corridorFrame=-1;
    megamix::layers::cableFrame=-1;
    const bool behind=e.active && e.phase==5 && e.tick && e.tick<=e.backstage() && !word(r,multiActor);
    megamix::layers::corridor.store(behind,std::memory_order_relaxed);
    const bool mist=!behind && megamix::isHavoc() && !megamix::pyro::stockOnly() &&
        (e.active ? e.phase==5 : word(r,0x159628)==10 && half(r,0x457a4)==0x2a);
    megamix::pyro::graveMist(mist);
    if (!e.active) return;
    const unsigned tick = e.tick-1;
    if (e.phase==3 && e.ice()) {
        const float sweep=ease(tick/252.f);
        shot(r,528-780*sweep,460-236*sweep,-790+1680*sweep,168+110*sweep,730+1570*sweep);
        return;
    }
    if (e.phase == 3 && e.id == kane && !megamix::pyro::stockOnly()) {
        const float deck = e.flat() ? 0 : 160;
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
    if (e.phase==3 && e.ddp && (!e.slot() || e.gold())) {
        if (tick<155) {
            const float p=ease(tick/155.f);
            shot(r,655-325*p,510-208*p,-585-190*p,180,275,-50+50*p);
        } else {
            float p=ease((tick-155)/85.f), deck=e.flat()?0:150;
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
    // The entrance loader always attaches the held item to node 17.
    // Use the other wrist only while the chair belongs to this solo actor.
    // The match allocator still sees an untouched native attachment.
    if (e.chair() && !word(r,multiActor) && r[0xa9c73^3]==11 &&
        word(r,0x84630)==0x80092b5c) {
        if (!e.holding) {
            for (unsigned i=0;i<e.grip.size();i++) e.grip[i]=word(r,0xa9c74+i*4);
            e.holding=true;
        }
        write32(r,0x84630,leftWrist);
        // Node 9 is the mirror of 17. Node 10 is the end of the hand.
        // Start at the fingers and rotate the whole prop with the wrist.
    }
    if (e.holding && word(r,0x84630)==leftWrist && r[0xa9c73^3]==11) {
        const float key=float(tick)-e.approach();
        // Grip the lower rail overhead, slide the hand towards the
        // hinge to strum, then return to the top edge for the walk.
        const float high=ease(key/14)*(1-ease((key-23)/19));
        const float play=ease((key-23)/19)*(1-ease((key-96)/20));
        vec(r,0xa9c74,e.phase==5?49*high+13*play:0,-8,40);
        for (unsigned i=0;i<4;++i) write32(r,0xa9c80+4*i,0);
    }
    if (e.rafters && !word(r,multiActor)) {
        if (e.phase==5) {
            // Hold the real stage and its media, with the wrestler off set.
            place(r,o,1800,0,350,0,hunterIdle,tick%39);
            const float push=ease(tick/106.f);
            shot(r,88*(1-push),178-32*push,-815+211*push,178-61*push,12);
            return;
        }
        if (e.phase==6) {
            // Brake into a soft two-foot landing and take up the slack
            // before the celebration. No ramp or slide transition.
            const float t=ease(tick/145.f);
            const float y=90+923*(1-t);
            const float x=22*std::sin(.044f*tick)*(1-t);
            place(r,o,x,y,0,256*(1-t),0x3073,tick%24);
            write32(r,0x1056e0,-6);
            megamix::layers::cableFrame=int(tick);
            shot(r,-312+462*t,321+336*(1-t),-690+153*t,y+100,0,x);
            return;
        }
    }
    if (e.phase == 5 && !word(r, multiActor) && e.revengeIntro()) {
        if (e.backstage()) {
            // Cutaway time must never advance the lower third. Feed the
            // original 32/96/16 fade from one monotonic stage interval.
            const unsigned elapsed=tick-e.backstage();
            write32(r,nameplate,elapsed<144 ? ((e.player<<8)|(elapsed+1)) : 0);
        } else if (e.titleDone) write32(r, nameplate, 0);
        diamondEntrance(r, o, tick, e);
        return;
    }
    if (e.phase==5 && e.game()) {
        const float depth=std::bit_cast<float>(word(r,o+0x25c));
        const bool bow=half(r,o+currentPose)==hunterStage;
        if (bow || word(r,stageMode)==6 || word(r,stageMode)==4) {
            // Carry the camera through the last stride and into the bow.
            // Waiting for currentPose here used to expose a one-tick cut.
            const float f=bow?half(r,o+poseFrame):0;
            const float move=ease((-depth-150)/362.f);
            const float push=ease(f/103.f)-ease((f-195.f)/39.f);
            const float angle=ease((f-120.f)/50.f)-ease((f-193.f)/41.f);
            shot(r,76+92*push+181*(1-move)+180*angle,124+44*push+88*(1-move),
                 depth-538+156*push+123*angle,123+21*push,depth);
        }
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
        const unsigned aisle = e.aisleTicks - e.entryTicks() - e.matWalk();
        // This No Mercy floor-to-ring motion carries its own 90 cm rise
        // and 210 cm forward travel. Anchor it at the apron, then resume
        // walking on the mat from its final location.
        if (tick >= aisle) {
            if (e.giant()) { giantEntry(r,o,tick-aisle); return; }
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
                if (!f) rebase(r,slide);
                if (e.champ() || e.ice()) { corner(r,o,f,false); return; }
                vec(r, o+0x254, 0, 90, 140 - f*4.f);
                write16(r, o+pose, e.walk);
                write16(r, o+poseFrame, e.walk==tazzWalk ? f%32 : f%e.period());
                shot(r, 380, 360, -102, 185, 130 - f*3.7f);
            }
            return;
        }
        const float z = (e.revengeIntro() && e.nitro ? runStart : rampStart) - e.stride*tick;
        const float y = e.flat() ? 0.f : floorY(z);
        vec(r, o+0x254, 0, y + (e.followsRamp() ? bootOffset(r,e,z) : 0), z);
        write16(r, o+pose, e.sprint() ? run : e.walk);
        if (e.revengeIntro()) {
            write32(r,o+0x260,2048);
            write16(r, o+poseFrame, tick % (e.sprint()?runCycle:e.period()));
        }
        else if (e.giant() && e.walk==walk)
            write16(r,o+poseFrame,(tick+39+24-aisle%39)%39);
        aisleShot(r,y,z,e.sprint(),e.ice());
    } else {
        if (e.ice()) {
            if (tick<iceCorner) { corner(r,o,tick,true); return; }
            if (tick<iceCentre) {
                const float t=tick-iceCorner, walkIn=ease((t-4)/69);
                const float yaw=1536-2048*ease(t/14)+512*ease((t-59)/16);
                place(r,o,-156*(1-walkIn),90,159*(1-walkIn),yaw,walk,(tick-iceCorner)%39);
                shot(r,302-236*walkIn,304+55*walkIn,-452-138*walkIn,182,104*(1-walkIn),-98*(1-walkIn));
                return;
            }
            const auto first=tick<iceStrike?iceCentre:tick<iceSecond?iceStrike:tick<iceSalute?iceSecond:iceSalute;
            const auto clip=first==iceCentre?0x6d41u:first==iceStrike?0x67f0u:first==iceSecond?0x67f8u:e.ringClip();
            place(r,o,0,90,0,0,clip,std::min(tick,iceEnd-1)-first);
            float t=ease((tick-iceCentre)/float(iceEnd-iceCentre));
            const float finish=ease((float(tick)-iceSalute)/62.f);
            shot(r,212-399*t,390-136*finish,-568+168*finish,177+36*finish,0);
            return;
        }
        if (e.champ()) { corner(r,o,std::min(tick,e.duration-1),true); return; }
        vec(r, o+0x254, 0, 90, 0);
        write16(r, o+pose, e.finale);
        write16(r, o+poseFrame, std::min(tick, e.duration-1));
        if (e.chair()) {
            const float pan=ease(tick/float(std::max(1u,e.duration)));
            shot(r,-116+254*pan,247,-446,196,0);
            return;
        }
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

// In the guest the neck and head use absolute angles. Work on the
// single decoded sample, before the hierarchy and Smooth 60 capture it.
// The camera, managers and other copies of the action retain their poses.
extern "C" void nm_walk_gaze(uint8_t* r,unsigned slot) {
    const auto& e=entrance;
    if (slot || !e.active) return;
    auto rotate=[&](unsigned joint,unsigned axis,float degrees,float amount) {
        const unsigned addr=0xa1130+joint*jointStride+axis*4;
        const float angle=std::bit_cast<float>(word(r,addr));
        if (std::isfinite(angle)) write32(r,addr,std::bit_cast<uint32_t>(
            angle+amount*std::remainder(degrees-angle,360.f)));
    };
    // The 306D weapon walk is right-handed. Keep the native gait and torso
    // sway, give the other elbow room for the folded chair. 80012BE0 uses
    // absolute XYZ angles. The local +Z of the left wrist runs up the rails.
    if (e.chair() && e.holding && e.tick && e.phase>=5 && e.phase<=7 &&
        !word(r,multiActor) && word(r,0x84630)==leftWrist && r[0xa9c73^3]==11) {
        const float t=float(e.tick-1);
        const float beat=std::sin(t*6.2831853f/25);
        const float key=t-e.approach();
        const bool stage=e.phase==5;
        const float lift=stage?ease((key+2)/14)*(1-ease((key-23)/19)):0;
        const float play=stage?ease((key-23)/19)*(1-ease((key-96)/20)):0;
        const float salute=e.phase==6?ease((t-42)/19)*(1-ease((t-94)/22)):0;
        const float riff=std::sin((key-42)*.414f);
        const float slideTime=t-(int(e.aisleTicks)-int(e.entryTicks()+e.matWalk()));
        const float dive=e.phase==6?ease((slideTime+15)/16)*(1-ease((slideTime-slideTicks+12)/22)):0;
        const float dance=e.phase==7?ease(t/10):0;
        const float arms=1-dance;
        auto joint=[&](unsigned j,float pitch,float yaw,float roll,float alpha=1.f){
            rotate(j,0,pitch,alpha);rotate(j,1,yaw,alpha);rotate(j,2,roll,alpha);
        };
        auto blend=[&](float base,float high,float guitar,float raised,float slide){
            return base+lift*(high-base)+play*(guitar-base)+salute*(raised-base)+dive*(slide-base);
        };
        joint(12,blend(185+6*beat,337,205,326,233),0,blend(208,198,212,202,228),arms);
        joint(11,blend(213+4*beat,375,307+4*riff,372,267),0,blend(186,163,177,181,185),arms);
        const float pitch=blend(61+3*beat,90,80,242,-18);
        const float yaw=blend(-19,90,63+3*riff,-28,-61);
        const float roll=blend(-57,0,0,-10,-14);
        joint(9,pitch,yaw,roll);
        joint(10,pitch,yaw,roll-40);
        const float action=lift+play;
        if (action>0) {
            // A two-handed lift, then the left hand supports the neck
            // while the right crosses the seat on alternating downstrokes.
            const float g=play/action;
            joint(19,337-100*g,0,162-6*g,action);
            joint(16,375+g*(-120+33*riff),0,197+g*(28+6*riff),action);
            joint(17,342+g*(-72+26*riff),0,200+g*13,action);
            joint(18,342+g*(-72+26*riff),0,232+g*13,action);
            joint(3,184-11*g+g*3*riff,0,180+g*6,action);
            joint(4,184-12*g,0,180+g*5,action);
            joint(5,202-g*(32+7*riff),-10*g,180+4*g,action);
        }
    }
    if (e.ice() && e.phase==7 && e.tick && e.tick<=iceCorner) {
        // The shared climb's 43CF track reaches 282 degrees of pitch.
        // Use a level gaze in the actor's local frame. Retain the original
        // body turn, grip and dismount, including the Rock's own head keys.
        const float f=float(e.tick-1);
        const float weight=ease((f-32)/18)*(1-ease((f-164)/22));
        if (weight>0) {
            const float yaw=25+32*ease((f-44)/38)-61*ease((f-90)/55)+16*ease((f-151)/26);
            rotate(5,0,180,weight);
            rotate(5,1,yaw,weight);
            rotate(5,2,180,weight);
        }
        return;
    }
    if (!e.game() && !e.gold()) return;
    const int frame=e.gold() ? nm_walk_diamond_frame(r) : nm_walk_water_frame(r);
    if (frame<0) return;
    auto pitch=[&](unsigned joint,float degrees,float amount) { rotate(joint,0,degrees,amount); };
    if (e.gold()) {
        if (e.curtain()) {
            float bow=ease(frame/32.f)*(1-ease((frame-201.f)/36.f));
            pitch(4,163, bow);
            pitch(5,155, bow);
        }
        return;
    }
    if (e.phase==5 && frame<16) {
        const float settle=1-ease(frame/16.f);
        pitch(4,178,settle);
        pitch(5,178,settle);
    }
    const float breath=ease((frame-163.f)/12.f)-ease((frame-190.f)/13.f);
    if (breath>0) {
        pitch(4,e.phase==7?223.f:180.f,breath);
        pitch(5,e.phase==7?268.f:183.f,breath);
    }
}

// A Revenge motion is an independent, read-only source for the game's existing
// 98-byte keyframe decoder. The stock decoder still evaluates the joint tracks
// and their intermediate samples. No No Mercy file or move slot is replaced.
extern "C" int nm_motion_private(unsigned id) {
    if (uint16_t(id)==0x6d41 || uint16_t(id)==0x67f0 || uint16_t(id)==0x67f8) return 1;
    for (const auto& who:megamix::roster::imports)
        if (uint16_t(id)==foreignBase+who.stage || uint16_t(id)==foreignBase+who.salute) return true;
    return
           uint16_t(id)==apronWater || megamix::cutter::track(id);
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
    const unsigned salute=foreignBase+megamix::roster::imports[
        megamix::roster::edition(word(ram,0x1064b0))].salute;
    if (menuPose && uint32_t(ctx->r4) == actor && action >= 0xe3 && action <= 0xe5 &&
        !motion(salute).empty()) {
        ctx->r2 = salute;
        return 1;
    }
    if (megamix::cutter::track(action)) {
        if (clipData(action).empty()) return 0;
    } else if (action==apronWater) {
        if (!entrance.active || !entrance.game() || entrance.phase!=7 ||
            uint32_t(ctx->r4)!=actor || clipData(action).empty()) return 0;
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
    else ctx->r2 = megamix::cutter::track(ctx->r4) ? megamix::cutter::exitState(ctx->r4)
                                                   : be16(data,0) >> 10;
    return 1;
}
extern "C" int nm_motion_status(const uint8_t* r, recomp_context* ctx) {
    const unsigned slot = uint16_t(ctx->r4);
    if (slot >= 4 || !nm_motion_private(half(r, cache + slot*cacheStride + 4))) return 0;
    const unsigned id=half(r, cache + slot*cacheStride + 4);
    ctx->r2 = megamix::cutter::track(id) ? megamix::cutter::status(id) : 0;
    return 1;
}

// Equivalent of the 27-byte descriptor produced by 80011BD8, in Rev 1
// units. The game reads it for recovery, facing and the defender's fall.
extern "C" void nm_motion_descriptor(uint8_t* r, const recomp_context* ctx) {
    const unsigned id=uint16_t(ctx->r5);
    if (!megamix::cutter::track(id)) return;
    const auto data=clipData(id);
    unsigned at=uint32_t(ctx->r4)-0x80000000u;
    if (data.empty() || at<0x400 || at>0x800000-27 || at%4) return;
    write32(r,at,4*(be16(data,0)&1023));
    const auto& role=megamix::cutter::role(id);
    const auto& move=megamix::cutter::move(id);
    for (unsigned i=4;i<27;++i) r[(at+i)^3]=0;
    auto put=[&](unsigned i,uint8_t v) { r[(at+i)^3]=v; };
    put(4,role.ticks); put(6,role.flags&15); put(7,role.exit);
    put(15,255); put(17,255); put(20,role.recovery);
    put(23,role.flags>>4);
    if (id&1) {
        put(10,role.impact); put(21,role.impact);
        if (role.flags==0x91) put(25,5);
    } else if (move.release) {
        if (role.flags&0x60) put(25,4);
        put(26,move.release);
    }
    if (role.flags&1) put(16,1);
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
