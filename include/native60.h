#pragma once
#include "recomp.h"

#ifdef __cplusplus
extern "C" {
#endif

void nm_end_match(void);
uint32_t nm_layer_sync(uint32_t task, uint32_t last);
void nm_entrance_phase(unsigned phase);
void nm_draw_entrance_half_tick(uint8_t *rdram, const recomp_context *ctx);
void nm_latch_interval(int drawing);
uint32_t nm_retraces_per_frame(void);
void nm_draw_half_tick(uint8_t *rdram, const recomp_context *ctx);
void nm_frame_submitted(const uint8_t *rdram);
void nm_snapshot_camera(const uint8_t *rdram, int enabled);

#ifdef __cplusplus
}
#endif
