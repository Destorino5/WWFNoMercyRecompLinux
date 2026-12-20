#include <cstring>
#include "megamix/cue.h"
#include "megamix/entrance_frame.h"
#include "megamix/pyro.h"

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

    float elapsed(int start) const {
        return start < 0 ? -1.f : float(tick - start) / 30.f;
    }
    void publish() const {
        setCue(effect, true, elapsed(first), phase == 7, elapsed(blast));
    }
} playback;

constexpr unsigned postDrop = 228; // hand drop in the 0x43e4 ring pose
constexpr unsigned fireSound = 0x40d;
constexpr unsigned jetSound = 0x411;

void play(uint8_t* ram, const recomp_context* ctx, unsigned sound) {
    if (playback.lastSound == playback.tick) return;
    playback.lastSound = playback.tick;
    // Route through the game's effect bank, volume and voice allocation.
    // Preserve the incoming guest registers, including the script argument.
    auto args = *ctx;
    args.r4 = sound;
    func_800173C0(ram, &args);
}

}

namespace megamix::cue {
void clear() {
    layers::entrance.store(false, std::memory_order_relaxed);
    playback = {};
    pyro::setCue(0, false, 0);
}

void update(uint8_t* ram, const recomp_context* ctx, uint32_t effect, bool rawArena,
            unsigned phase, unsigned tick) {
    layers::entrance.store(phase >= 3 && phase <= 7, std::memory_order_relaxed);
    if (!rawArena || pyro::stockOnly() || (effect != kTazz && effect != kKane) ||
        (phase != 3 && !(phase == 7 && effect == kKane))) {
        playback = {};
        pyro::setCue(0, false, 0);
        return;
    }
    if (phase != playback.phase || effect != playback.effect || int(tick) < playback.tick)
        playback = {effect, phase};
    playback.tick = int(tick);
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
    if (playback.effect == kTazz && pattern == 0x20) {
        if (group == 0) {
            // Type 7 has no sound in the original. Use the existing jet
            // ignition once per four-emitter volley, never per particle.
            if (playback.first < 0) playback.first = playback.tick;
            play(ram, ctx, jetSound);
        } else if (group == 1) {
            playback.blast = playback.tick;
        }
    } else if (playback.effect == kKane && pattern == 0x10 && group == 0) {
        playback.first = playback.tick;
    }
    playback.publish();
}

// Skip just the superseded billboard draw. The original effects still
// advance and issue their light flashes and single 0x40D/0x410 sounds.
extern "C" int nm_cue_replaces_sprite(unsigned type) {
    if (playback.phase != 3) return 0;
    if (playback.effect == kKane) return type == 3 && playback.first >= 0;
    if (playback.effect == kTazz)
        return (type == 7 && playback.first >= 0) || (type == 11 && playback.blast >= 0);
    return 0;
}
