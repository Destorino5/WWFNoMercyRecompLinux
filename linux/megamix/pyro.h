#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>

// New host effect IDs use a 32-bit PY namespace. No ROM effect data, creator
// presets, animation commands or N64 RAM slots are patched by the renderer.
namespace megamix::pyro {
inline constexpr uint32_t kKane = 0x50590001u;
inline constexpr uint32_t kTazz = 0x50590002u;
inline constexpr uint32_t kTazzExplosion = 0x50590003u;
inline constexpr uint32_t kDiamond = 0x50590004u;
inline constexpr uint32_t kWater = 0x50590005u;
inline constexpr uint32_t kCanopy = 0x50590006u;
inline constexpr uint32_t kDudleys = 0x50590007u, kJericho = 0x50590008u;
inline constexpr uint32_t kOriginal2 = 0x50590009u, kOriginal7 = 0x5059000au;
inline constexpr uint32_t kHaze = 0x5059000bu, kDudleySky = 0x5059000cu;
inline constexpr uint32_t kBooker = 0x5059000du, kGoldberg = 0x5059000eu, kGraves = 0x5059000fu;
inline constexpr uint32_t kGlacier = 0x50590010u;
// Shared entrance timeline, in 30 Hz script ticks.
inline constexpr unsigned iceCorner=205, iceCentre=iceCorner+76;
inline constexpr unsigned iceStrike=iceCentre+245, iceSecond=iceStrike+40;
inline constexpr unsigned iceSalute=iceSecond+38, iceEnd=iceSalute+93;
inline std::atomic<unsigned> cemetery{0};
inline void graveMist(bool on) {
    if (on) cemetery.fetch_add(1,std::memory_order_relaxed);
    else cemetery.store(0,std::memory_order_relaxed);
}
constexpr uint32_t stagePreset(unsigned profile) {
    constexpr uint32_t patterns[]{0,kKane,kTazz,kDudleys,kJericho,kOriginal2,kOriginal7,0};
    return patterns[(profile>>4)&7];
}
struct Effect {
    uint32_t id;
    const char *name;
    bool ring;
};
inline constexpr std::array<Effect, 16> effects{{
    {kKane, "Kane | fire columns", true},
    {kTazz, "Tazz | smoke bank", false},
    {kTazzExplosion, "Tazz | stage explosion", false},
    {kDiamond, "DDP | three white charges", false},
    {kWater, "Triple H | water and spotlights", true},
    {kCanopy, "DDP | house spotlights", false},
    {kDudleys, "Dudley Boyz / Original 3 | staggered charges", false},
    {kJericho, "Jericho | white broadside", false},
    {kOriginal2, "Original 2 | gold fan", false},
    {kOriginal7, "Original 7 | silver fan", false},
    {kHaze, "Tazz | walkout haze", false},
    {kDudleySky, "Dudley Boyz | red flare into staggered charges", false},
    {kBooker, "Booker T | fire salute", false},
    {kGoldberg, "Goldberg | spark curtain", false},
    {kGlacier, "Glacier | lights, snow and lasers", true},
    {kGraves, "Halloween Havoc | grave fog", false}
}};
inline constexpr const Effect *lookup(uint32_t id) {
    for (const auto &effect : effects) {
        if (effect.id == id) return &effect;
    }
    return nullptr;
}

inline bool stockOnly() {
    static const bool stock = [] {
        const char *value = std::getenv("NM_PYRO_STOCK");
        return value && value[0] == '1';
    }();
    return stock;
}

// Extend the emission window for inspection, leaving the animation,
// ignition, initial flash, velocities and sound on the game clock.
inline bool extended() {
    static const bool enabled = [] {
        const char *value = std::getenv("NM_PYRO_EXTENDED");
        return !stockOnly() && (!value || value[0] != '0');
    }();
    return enabled;
}

inline std::atomic<bool> walkLight{false}, steadyHouse{false};
inline void setWalkLight(bool active) {
    walkLight.store(active, std::memory_order_relaxed);
}

struct Cue {
    uint32_t id = 0;
    float seconds = 0;
    bool ring = false;
    float explosionSeconds = -1.0f;
    bool litWalk = false;
    bool flat = false;
    bool steady = false;
    unsigned venue = 0, groups = 0;
    unsigned graveTick=0;
    constexpr unsigned rig() const {
        if (id==kGlacier) return 1u<<14;
        if (id==kBooker) return 69u;
        if (id==kGoldberg) return 70u;
        if (id==kGraves) return 71u;
        if (id==kDudleys || id==kDudleySky) return 64u;
        if (id==kJericho) return 65u;
        if (id==kOriginal2) return 66u;
        if (id==kOriginal7) return 67u;
        if (id==kHaze) return 68u;
        if (id==kWater) return ring ? 6u : 5u;
        if (id==kCanopy) return 7u;
        if (id==kDiamond && !ring) return 4u;
        return id == kKane ? (ring ? 3u : 1u) : ((id == kTazz || id == kTazzExplosion) && !ring ? 2u : 0u);
    }
    unsigned shaderRig() const {
        return rig() | (id && extended() ? 8u : 0u) | (litWalk ? 16u : 0u) | (flat ? 32u : 0u) | (venue<<7) | (groups<<11);
    }
};

// Publish the two independent clocks in the same atomic word as the rig.
// The high bit of PY IDs is always clear. Each clock holds quarters of a
// millisecond with a reserved inactive value. An empty cue is all zeroes.
inline std::atomic<uint64_t> published{0};
inline constexpr float lifetime = 4.9f;
inline constexpr float lastFountain = 10.f * 28.f / 30.f;
inline constexpr uint16_t inactive = 0xffff;
static_assert((lastFountain + lifetime) * 4000.0f < inactive - 1);
// The curtain and 1D14 run on one continuous motion clock. The
// final sparks must survive even with the shorter general pyro tail.
inline constexpr float goldDuration = (238+186)/30.f;
static_assert(goldDuration*4000.f < inactive-1);
inline uint16_t clockSample(float time, float end) {
    return time >= 0 && time < end ? uint16_t(time * 4000.f + 0.5f) : inactive;
}
inline uint16_t encode(float time, float lastIgnition = 0.f) {
    return clockSample(time,lastIgnition + (extended() ? lifetime : 4.2f));
}
inline float decode(uint16_t clock) {
    return clock == inactive ? -1.f : float(clock) * 0.00025f;
}
// Bit 15 is outside the assigned PY ordinals. Latch the deck and clocks
// together so a late render worker cannot read the following arena.
inline constexpr uint32_t flatBit = 0x8000;
static_assert([]{for (auto e : effects) if (e.id & 0xff00u) return false; return true;}());
inline void setCue(uint32_t id, bool enabled, float seconds, bool ringSpace = false,
                   float explosionSeconds = -1.f, bool flat = false,
                   unsigned venue = 0, unsigned groups = 0) {
    const Effect *effect = lookup(id);
    uint64_t next = 0;
    if (enabled && effect && (!ringSpace || effect->ring)) {
        const bool staged = id==kTazz || id==kWater || id==kCanopy;
        const uint16_t jets = id==kTazzExplosion ? inactive :
            id==kGlacier ? clockSample(seconds*.25f,16.f) :
            id==kGoldberg ? clockSample(seconds,goldDuration) :
            encode(seconds,staged ? lastFountain : 0.f);
        // The brothers use the second clock for the incoming flare. The
        // native group clock stays inactive until the first real dispatch.
        const uint16_t blast = id==kGlacier ? clockSample(explosionSeconds*.25f,16.f) :
            id == kTazzExplosion ? encode(seconds) :
            (id == kTazz || id == kDudleySky) ? encode(explosionSeconds) : inactive;
        if (jets != inactive || blast != inactive) {
            if (jets == inactive && id == kTazz) id = kTazzExplosion;
            next = (uint64_t(ringSpace) << 63) | (uint64_t(id | (flat ? flatBit : 0u) | ((venue&15)<<8) | ((groups&7)<<12)) << 32) | (uint64_t(blast) << 16) | jets;
        }
    }
    published.store(next, std::memory_order_relaxed);
}

inline Cue readCue() {
    const uint64_t v = published.load(std::memory_order_relaxed);
    Cue result{};
    if (v) result = {uint32_t(v >> 32) & 0x7fff00ffu, decode(uint16_t(v)), bool(v >> 63), decode(uint16_t(v >> 16))};
    // The longer routine uses one millisecond per unit in both clocks.
    if (result.id==kGlacier) {
        result.seconds*=4;
        if (result.explosionSeconds>=0) result.explosionSeconds*=4;
    }
    result.flat = (uint32_t(v >> 32) & flatBit) != 0;
    result.venue = (v>>40)&15u;
    result.groups = (v>>44)&7u;
    result.steady = steadyHouse.load(std::memory_order_relaxed);
    result.litWalk = walkLight.load(std::memory_order_relaxed);
    result.graveTick=cemetery.load(std::memory_order_relaxed);
    if (result.graveTick && !result.id) result.id=kGraves;
    return result;
}

// Both canvases have 16 triangles, followed by the eight-triangle skirt.
// Nitro groups them in four draws. No Mercy uses eight. Reject partial
// matches so the ring jets never attach to a crowd or post projection.
template<class Triangles>
constexpr bool canvasPass(unsigned draws, Triangles triangles) {
    // WCW pay-per-views submit the segmented 16-triangle canvas as
    // one draw after the four skirts and the central two-triangle print.
    if (draws == 6) {
        constexpr unsigned wcw[] = {4, 2, 4, 4, 4, 16};
        for (unsigned i=0;i<draws;++i) if (triangles(i)!=wcw[i]) return false;
        return true;
    }
    if (draws != 5 && draws != 9) return false;
    const unsigned panels = draws - 1;
    if (triangles(panels) != 8) return false;
    for (unsigned i = 0; i < panels; ++i)
        if (triangles(i) != 16 / panels) return false;
    return true;
}

struct Frame {
    Cue last{}, current{}, draw{};
    uint64_t serial = UINT64_MAX;
    uint64_t layer = UINT64_MAX;
    uint64_t chosen = UINT64_MAX;
    bool emitted = false;

    // The arena, actors and overlays are submitted separately. Latch one
    // time per colour-buffer run. Render once per subframe of the arena
    // layer so the wrestler and name graphics can occlude the effects.
    void begin(uint64_t run, uint64_t workload, float weight, Cue event) {
        if (run != serial) {
            last = current;
            current = event;
            serial = run;
            chosen = UINT64_MAX;
        }
        draw = current;
        if (last.rig() == current.rig() && last.flat == current.flat && last.venue==current.venue &&
            (current.id!=kGlacier || last.groups==current.groups)) {
            auto blend = [weight](float from, float to) {
                const float delta = to - from;
                return from >= 0 && delta > 0 && delta < 0.12f
                    ? from + std::clamp(weight, 0.0f, 1.0f) * delta : to;
            };
            draw.seconds = blend(last.seconds, current.seconds);
            draw.explosionSeconds = blend(last.explosionSeconds, current.explosionSeconds);
        }
        layer = workload;
        emitted = false;
    }

    bool choose() {
        if (!draw.id || emitted) return false;
        if (chosen == UINT64_MAX) chosen = layer;
        if (chosen != layer) return false;
        emitted = true;
        return true;
    }
};
inline thread_local Frame frame{};
} // namespace megamix::pyro
