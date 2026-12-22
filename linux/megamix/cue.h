#pragma once

#include "recomp.h"

#ifdef __cplusplus
namespace megamix::cue {
void update(uint8_t* ram, const recomp_context* ctx, uint32_t effect,
            unsigned phase, unsigned tick, bool flat = false, int poseFrame = -1, unsigned venue = 0);
void clear(uint8_t* ram=nullptr);
}

extern "C" {
#endif
void nm_cue_stage_group(uint8_t* ram, const recomp_context* ctx);
void nm_cue_house_lights(uint8_t* ram);
int nm_cue_replaces_sprite(unsigned type);
#ifdef __cplusplus
}
#endif
