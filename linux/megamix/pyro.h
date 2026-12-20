#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

// New host effect IDs use a 32-bit PY namespace. No ROM effect data, creator
// presets, animation commands or N64 RAM slots are patched by the renderer.
namespace megamix::pyro {
inline constexpr uint32_t kKane = 0x50590001u;
inline constexpr uint32_t kTazz = 0x50590002u;
struct Effect {
    uint32_t id;
    const char *name;
    bool ring;
};
inline constexpr std::array<Effect, 2> effects{{
    {kKane, "Kane | fire columns", true},
    {kTazz, "Tazz | amber fountains", false}
}};
inline constexpr const Effect *lookup(uint32_t id) {
    for (const auto &effect : effects) {
        if (effect.id == id) return &effect;
    }
    return nullptr;
}

struct Cue {
    uint32_t id = 0;
    float seconds = 0;
    bool ring = false;
    constexpr unsigned rig() const {
        return id == kKane ? (ring ? 3u : 1u) : (id == kTazz && !ring ? 2u : 0u);
    }
};

// A single word crosses from the game thread to RT64, including the rig, so
// a cut cannot combine one wrestler's source positions with another's clock.
inline std::atomic<uint64_t> published{0};
inline constexpr float lifetime = 4.2f;
inline void setCue(uint32_t id, bool raw, float seconds, bool ringSpace = false) {
    const Effect *effect = lookup(id);
    uint64_t next = 0;
    if (raw && effect && (!ringSpace || effect->ring) && seconds >= 0 && seconds < lifetime) {
        next = (uint64_t(id) << 32) | (uint64_t(ringSpace) << 31) | uint32_t(seconds * 1000000.0f);
    }
    published.store(next, std::memory_order_relaxed);
}

inline Cue readCue() {
    const uint64_t v = published.load(std::memory_order_relaxed);
    return {uint32_t(v >> 32), float(v & 0x7fffffffu) * 1e-6f, bool(v & 0x80000000u)};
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
        const float delta = current.seconds - last.seconds;
        if (last.rig() == current.rig() && delta > 0.0f && delta < 0.12f) {
            draw.seconds = last.seconds + std::clamp(weight, 0.0f, 1.0f) * delta;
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
