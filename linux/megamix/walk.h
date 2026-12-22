#pragma once
#include "recomp.h"

#ifdef __cplusplus
#include <span>
namespace megamix { void prepareEntranceActions(std::span<const uint8_t> rom); }
extern "C" {
#endif
void nm_megamix_entrance(uint8_t* rdram, unsigned playerZeroBased, unsigned wrestlerID,
                          unsigned phase, unsigned tickInPhase, unsigned venue, const recomp_context* ctx);
void nm_walk_begin(uint8_t* rdram, const recomp_context* ctx);
int nm_walk_snow_frame(void);
int nm_walk_water_frame(const uint8_t* rdram);
int nm_walk_diamond_frame(const uint8_t* rdram);
void nm_walk_gaze(uint8_t* rdram, unsigned slot);
void nm_walk_title(uint8_t* rdram);
void nm_walk_draw(uint8_t* rdram);
void nm_walk_stage_root(uint8_t* rdram, unsigned pos, unsigned root, unsigned angle);
void nm_walk_rope_built(uint8_t* rdram,unsigned side);
void nm_walk_camera(uint8_t* rdram);
void nm_walk_stop(uint8_t* rdram, const recomp_context* ctx);
int nm_motion_private(unsigned file);
int nm_motion_header(recomp_context* ctx, unsigned field);
void nm_motion_descriptor(uint8_t* rdram, const recomp_context* ctx);
uint32_t nm_finisher_events(uint8_t*, unsigned);
int nm_motion_status(const uint8_t* rdram, recomp_context* ctx);
int nm_motion_resolve(const uint8_t* rdram, recomp_context* ctx);
int nm_motion_seek(uint8_t* rdram, const recomp_context* ctx);
int nm_motion_frame(uint8_t* rdram, const recomp_context* ctx, int first);
#ifdef __cplusplus
}
#endif
