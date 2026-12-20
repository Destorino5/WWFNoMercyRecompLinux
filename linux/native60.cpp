// USA Rev 1, matches and Megamix solo entrances. The simulation is still 30 Hz.
// Run the game's joint solver and submit an extra scene after HUD setup
// and before the normal submission. Never advance inputs, AI, hit detection, RNG or audio here.
#include "native60.h"
#include "native60_timing.h"
#include "megamix/display.h"
#include "megamix/entrance_frame.h"
#include "smooth_schedule.h"
#include "prop_motion.h"

#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern "C" {
void func_80012BE0(uint8_t*, recomp_context*); // joint angles -> local part transforms
void func_80002268(uint8_t*, recomp_context*); // actor hierarchy -> world
void func_80001E08(uint8_t*, recomp_context*); // world x camera -> clip
void wcw_interp_process_multiply(uint32_t, uint32_t, uint32_t, const float*, const float*);
void func_80003050(uint8_t*, recomp_context*); // synchronous handoff to the graphics scheduler
}

namespace {
using Matrix = std::array<float, 16>;
using Clock = std::chrono::steady_clock;
constexpr unsigned camera = 0x62ba8, actors = 0x91cc0, joints = 0xa1130;
constexpr unsigned actorBytes = 0xdc, slotBytes = 28 * actorBytes;
constexpr unsigned jointBytes = 0x7c, poseBytes = 23 * jointBytes;
constexpr unsigned drawOrder = 0x60ba0, drawCount = 0x619b2;
constexpr unsigned maxDraws = (drawCount - drawOrder) / 4;
// 80024F84 updates six independent actors before the 80084B58 effect
// root. Even with a hand parent they are not in its child list.
constexpr unsigned props = 0x84630, propCount = 6;
static_assert(props + actorBytes * propCount == 0x84b58);
constexpr unsigned local = 0x1c, world = 0x5c, clip = 0x9c;
constexpr unsigned venueId = 0x159628, slotIds = 0x16b920, taskIndex = 0x144ca8;
// The game thread owns all pose history. The entrance overlay has its
// own pair of graphics tasks and only one active wrestler in slot zero.
constexpr unsigned introIndex = 0xf2974;
unsigned entrancePhase = 0;
std::atomic_bool soloWalk{false};
using nomercy::singleRetrace;
thread_local nomercy::GraphicsInterval interval;
bool submittedExtra = false;
nomercy::SampleClock sampleClock;

bool flag(const char* key) {
    const char* value = std::getenv(key);
    return value && !std::strcmp(value, "1");
}
template<class T> T read(const uint8_t* ram, unsigned pos) {
    T value;
    std::memcpy(&value, ram + pos, sizeof value);
    return value;
}
template<class T> void write(uint8_t* ram, unsigned pos, const T& value) {
    std::memcpy(ram + pos, &value, sizeof value);
}
uint16_t half(const uint8_t* ram, unsigned pos) {
    return read<uint16_t>(ram, pos ^ 2);
}
using AnglesAndPosition = std::array<float, 6>;
struct Wrestler {
    uint16_t id;
    Matrix root;
    std::array<float, 3> pelvis;
    std::array<AnglesAndPosition, 19> pose;
};
struct Sample {
    uint32_t venue;
    Matrix vp;
    std::array<Wrestler, 4> slots;
    std::array<nomercy::prop::Sample, propCount> equipment;
};
Sample previous;
bool haveHistory = false;
unsigned ticks, changed;
Clock::time_point start;
bool logFrames;
uint32_t midHash;
uint32_t pose_hash(const uint8_t* ram) {
    uint32_t value = 0;
    for (unsigned i = 1; i <= 19; ++i) {
        for (unsigned j = 0; j < 16; ++j) {
            value = value * 31 + read<uint32_t>(ram, actors + i * actorBytes + clip + 4 * j);
        }
    }
    return value;
}

unsigned introActors(const uint8_t* ram) {
    return read<uint32_t>(ram,0x106370)==0xffffffff ? 2u : 1u;
}

Sample capture(const uint8_t* ram, bool entrance) {
    Sample scene{};
    scene.vp = read<Matrix>(ram, camera);
    scene.venue = entrance ? 0 : read<uint32_t>(ram, venueId);
    for (unsigned i = 0; i < (entrance ? introActors(ram) : scene.slots.size()); ++i) {
        auto& s = scene.slots[i];
        s.id = entrance ? 0 : half(ram, slotIds + i * 2);
        if (s.id >= 0x8000) continue;
        const unsigned base = actors + i * slotBytes;
        s.root = read<Matrix>(ram, base + local);
        s.pelvis = read<decltype(s.pelvis)>(ram, base + actorBytes + world + 12 * sizeof(float));
        for (unsigned j = 0; j < s.pose.size(); ++j) {
            s.pose[j] = read<AnglesAndPosition>(ram, joints + i * poseBytes + (j + 1) * jointBytes);
        }
    }
    for (unsigned i=0; i<propCount; ++i) {
        const unsigned p=props+i*actorBytes;
        scene.equipment[i]={read<uint32_t>(ram,p),read<uint32_t>(ram,p+12),
                            read<uint32_t>(ram,p+20),read<Matrix>(ram,p+world)};
    }
    return scene;
}

// Root orientation is a scaled yaw. Retain the row lengths when turning.
bool root_half(const Matrix& a, Matrix& b) {
    for (unsigned j : {0u, 4u, 8u}) {
        float len2 = 0.f, sum2 = 0.f;
        for (unsigned k = j; k < j + 3; ++k) {
            len2 += b[k] * b[k];
            b[k] += a[k];
            sum2 += b[k] * b[k];
        }
        if (!(sum2 > len2)) return false;
        const float scale = std::sqrt(len2 / sum2);
        for (unsigned k = j; k < j + 3; ++k) b[k] *= scale;
    }
    return true;
}

void sample_wrestler(uint8_t* ram, recomp_context& scratch, unsigned i,
                     const Wrestler& from, const Wrestler& to) {
    if (from.id != to.id || to.id >= 0x8000) return;
    for (unsigned j = 0; j < 3; ++j) {
        if (!(std::abs(from.pelvis[j] - to.pelvis[j]) <= 100.f)) return;
    }
    Matrix root = to.root;
    if (!root_half(from.root, root)) return;
    const unsigned base = actors + i * slotBytes;
    for (unsigned j = 0; j < to.pose.size(); ++j) {
        const auto& a = from.pose[j];
        const auto& b = to.pose[j];
        // The game's XYZ Euler solver (80010E50) can encode the same pose
        // with both outer angles shifted by 180 degrees. Avoid a half-turn
        // through the torso when the animation switches representations.
        float dx = std::remainder(b[0] - a[0], 360.f);
        float dy = std::remainder(b[1] - a[1], 360.f);
        float dz = std::remainder(b[2] - a[2], 360.f);
        if (std::abs(dx) > 90.f && std::abs(dz) > 90.f) {
            dx = std::remainder(dx + 180.f, 360.f);
            dy = std::remainder(180.f - b[1] - a[1], 360.f);
            dz = std::remainder(dz + 180.f, 360.f);
        }
        AnglesAndPosition joint{a[0] + dx * .5f, a[1] + dy * .5f, a[2] + dz * .5f,
                                (a[3] + b[3]) * .5f, (a[4] + b[4]) * .5f, (a[5] + b[5]) * .5f};
        write(ram, joints + i * poseBytes + (j + 1) * jointBytes, joint);
    }
    scratch.r4 = i;
    func_80012BE0(ram, &scratch);

    // A move can rebase the model's origin by a body length while the
    // pelvis barely moves. Interpolating that offset separately from the
    // turn makes the entire wrestler jump sideways for one draw. Place
    // joint 1 at the midpoint of its two world positions instead.
    const auto hip = read<Matrix>(ram, base + actorBytes + local);
    for (unsigned j = 0; j < 3; ++j) {
        const float offset = hip[12] * root[j] + hip[13] * root[4 + j] + hip[14] * root[8 + j];
        root[12 + j] = (from.pelvis[j] + to.pelvis[j]) * .5f - offset;
    }
    write(ram, base + local, root);
    scratch.r4 = (int32_t)(0x80000000u + base);
    func_80002268(ram, &scratch);
}

void sample_prop(uint8_t* ram, recomp_context& scratch, unsigned i, const Sample& current) {
    const auto& from=previous.equipment[i];
    const auto& to=current.equipment[i];
    const unsigned p=props+i*actorBytes;
    const unsigned parent=to.parent-0x80000000u-actors;
    if (parent<4*slotBytes && parent%actorBytes==0) {
        // Reuse this tick's grip offset, including the first tick of a
        // pickup. A grip is exact even on an arcing swing or hand change.
        scratch.r4=int32_t(0x80000000u+p+local);
        scratch.r5=int32_t(to.parent+world);
        scratch.r6=int32_t(0x80000000u+p+world);
        func_80001E08(ram,&scratch);
    } else if (!to.parent && from.world!=to.world) {
        Matrix middle;
        if (nomercy::prop::halfway(from,to,middle)) write(ram,p+world,middle);
    }
}
} // namespace

// The worker signals the match thread before it waits for VI. Read the
// interval once so the next scene or a pause cannot change that wait.
void nm_latch_interval(int drawing) {
    interval.latch(drawing != 0, singleRetrace.load());
}

uint32_t nm_retraces_per_frame() { return interval.retraces; }

uint32_t nm_layer_sync(uint32_t task, uint32_t last) {
    static const bool batch = !flag("NM_SPLIT_DRAWS");
    return interval.sync(task, last != 0, batch, soloWalk.load());
}

void nm_end_match() {
    entrancePhase = 0;
    soloWalk = false;
    nomercy::matchActive = false;
    nomercy::smoothScene = false;
    singleRetrace = false;
    haveHistory = false;
    submittedExtra = false;
    ticks = changed = 0;
}

void nm_entrance_phase(unsigned phase) {
    const unsigned next = phase >= 5 && phase <= 7 ? phase : 0;
    if (next == entrancePhase) return;
    entrancePhase = next;
    soloWalk = next != 0;
    logFrames = flag("NM_NATIVE_60_LOG");
    haveHistory = submittedExtra = false;
    nomercy::smoothScene = false;
    singleRetrace = false;
}

static void draw_sample(uint8_t* ram, const recomp_context* ctx, bool entrance) {
    const bool enabled = nomercy::smoothRequested.load();
    submittedExtra = false;
    midHash = 0;
    if (nomercy::smoothScene.load() != enabled) {
        haveHistory = false;
        singleRetrace = false;
        nomercy::smoothScene = enabled;
    }
    if (!enabled) return;
    const unsigned count = half(ram, drawCount);
    const unsigned index = read<uint32_t>(ram, entrance ? introIndex : taskIndex);
    const uint32_t tasks = entrance ? nomercy::introTasks : nomercy::matchTasks;
    const Sample current = capture(ram, entrance);
    // Only the match overlay stores pause in s6. Reject camera cuts and
    // never interpolate through a paused frame or venue transition.
    const bool paused = !entrance && ctx->r22 != 0;
    static unsigned lastCut = 0;
    const auto cut = megamix::layers::cutSerial.load();
    if (entrance && lastCut!=cut) haveHistory=false;
    lastCut=cut;
    const bool continuous = haveHistory && current.venue == previous.venue &&
        std::abs(previous.vp[15] - current.vp[15]) < 120.f &&
        std::abs(previous.vp[3] - current.vp[3]) < .18f &&
        std::abs(previous.vp[11] - current.vp[11]) < .18f;
    if (!continuous || count > maxDraws || index > 1 || paused ||
        (entrance && uint32_t(ctx->r4) != tasks + index * 8u)) {
        singleRetrace = false;
        previous = current;
        haveHistory = !paused;
        return;
    }
    // Missing one VI should cost a visual sample, not a whole extra wait.
    // The normal draw always runs. Bound catch-up after long stalls, and
    // reset the deadline on cuts, pauses and return from the launcher.
    static const bool fixed = flag("NM_NATIVE_60_FIXED");
    const bool onTime = sampleClock.take(Clock::now(), !singleRetrace.load());
    singleRetrace = true;
    if (!onTime && !fixed) {
        previous = current;
        return;
    }
    // The game already finalized visibility, depth order and HUD commands.
    // Only replace the matrix multiply from 800022D8. Running its culling
    // pass or sorting again can change the draw list on alternate frames.
    struct Projection {
        unsigned actor;
        Matrix mvp;
    };
    static std::array<Projection, maxDraws> projections;
    unsigned projected = 0;
    std::array<bool, propCount> visibleProps{};
    for (unsigned i = 0; i < count; ++i) {
        const unsigned object = read<uint32_t>(ram, drawOrder + i * 4) - 0x80000000u;
        if (object > 0x800000 - 44 || (object & 3)) {
            singleRetrace = false;
            haveHistory = false;
            return;
        }
        const unsigned actor = read<uint32_t>(ram, object + 4) - 0x80000000u;
        if (actor > 0x800000 - actorBytes || (actor & 3)) {
            singleRetrace = false;
            haveHistory = false;
            return;
        }
        // Match the projection guard at 8000231C, including hidden parts.
        if (read<uint32_t>(ram, actor + 0x18) & 0x80ff0000u) continue;
        if (actor-props<propCount*actorBytes && (actor-props)%actorBytes==0)
            visibleProps[(actor-props)/actorBytes]=true;
        projections[projected++] = {actor, read<Matrix>(ram, actor + clip)};
    }
    std::array<uint8_t, slotBytes * 4> savedActors;
    std::array<uint8_t, poseBytes * 4> savedJoints;
    std::memcpy(savedActors.data(), ram + actors, savedActors.size());
    std::memcpy(savedJoints.data(), ram + joints, savedJoints.size());
    recomp_context scratch = *ctx;
    for (unsigned i = 0; i < (entrance ? introActors(ram) : 4u); ++i) {
        sample_wrestler(ram, scratch, i, previous.slots[i], current.slots[i]);
    }
    for (unsigned i=0;i<propCount;++i)
        if (visibleProps[i]) sample_prop(ram,scratch,i,current);
    Matrix view;
    for (unsigned i = 0; i < 16; ++i) view[i] = (previous.vp[i] + current.vp[i]) * .5f;
    write(ram, camera, view);
    for (unsigned i = 0; i < projected; ++i) {
        const uint32_t base = 0x80000000u + projections[i].actor;
        scratch.r4 = (int32_t)(base + world);
        scratch.r5 = (int32_t)(0x80000000u + camera);
        scratch.r6 = (int32_t)(base + clip);
        func_80001E08(ram, &scratch);
    }
    if (entrance) {
        // 80001918 writes four primitive/environment colour pairs per tick.
        // The worker flips the bank at 80002F90 after *each draw*. Without
        // the copy the stage alternates with the previous fade or blackout.
        const unsigned bank = half(ram, 0x43610) & 1u;
        for (unsigned palette : {0x62b68u, 0x62b88u}) {
            std::memcpy(ram + palette + 16 * (bank ^ 1u), ram + palette + 16 * bank, 16);
        }
    }
    submittedExtra = true;
    if (logFrames) midHash = pose_hash(ram);
    scratch.r4 = (int32_t)(tasks + (index ^ 1u) * 8u);
    func_80003050(ram, &scratch);
    write(ram, camera, current.vp);
    std::memcpy(ram + actors, savedActors.data(), savedActors.size());
    std::memcpy(ram + joints, savedJoints.data(), savedJoints.size());
    for (unsigned i=0;i<propCount;++i)
        if (visibleProps[i]) write(ram,props+actorBytes*i+world,current.equipment[i].world);
    for (unsigned i = 0; i < projected; ++i) {
        const auto& entry = projections[i];
        write(ram, entry.actor + clip, entry.mvp);
        // guMtxF2L forwards RT64's model and camera by address. Restoring
        // guest memory alone leaves the extra pose attached to the normal draw.
        const uint32_t base = 0x80000000u + entry.actor;
        const auto model = read<Matrix>(ram, entry.actor + world);
        wcw_interp_process_multiply(base + clip, 0x80000000u + camera,
                                    base + world, model.data(), current.vp.data());
    }
    previous = current;
}

void nm_draw_entrance_half_tick(uint8_t* ram, const recomp_context* ctx) {
    if (!entrancePhase) return;
    draw_sample(ram, ctx, true);
    megamix::display::sample(submittedExtra);
    if (logFrames) {
        std::fprintf(stderr, "[entrance60] %u %u %08x %08x\n", entrancePhase,
                     submittedExtra ? 1u : 2u, midHash, pose_hash(ram));
    }
}

void nm_draw_half_tick(uint8_t* ram, const recomp_context* ctx) {
    nm_entrance_phase(0);
    const bool enabled = nomercy::smoothRequested.load();
    if (!ticks) {
        start = Clock::now();
        logFrames = flag("NM_NATIVE_60_LOG");
        if (enabled || logFrames) std::fprintf(stderr, "[match] %s\n", enabled ? "60 (Smooth)" : "30 (Original)");
    }
    nomercy::matchActive = true;
    draw_sample(ram, ctx, false);
}

void nm_frame_submitted(const uint8_t* ram) {
    ++ticks;
    megamix::display::sample(submittedExtra);
    if (!logFrames) return;
    const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - start);
    const uint32_t full = pose_hash(ram);
    if (submittedExtra && midHash != full) ++changed;
    // Tick, elapsed us, game counter, extra draw (1=yes, 2=no), middle and original
    // P1 pose fingerprints, changed count, P1 X/Z, match flags and venue.
    std::fprintf(stderr, "[n60] %u %lld %u %u %08x %08x %u %08x %08x %08x %08x\n",
        ticks, (long long)elapsed.count(), half(ram, 0x1532c0), submittedExtra ? 1u : 2u,
        midHash, full, changed, read<uint32_t>(ram, actors + world + 48),
        read<uint32_t>(ram, actors + world + 56),
        read<uint32_t>(ram, 0x97ec0), read<uint32_t>(ram, venueId));
}
