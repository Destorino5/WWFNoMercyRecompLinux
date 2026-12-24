#pragma once
#include "recomp.h"

#ifdef __cplusplus
extern "C" {
#else
#include <stdatomic.h>

// A slot is NULL until a mod replaces the corresponding game function.
// The guard is inside the original function, so direct and overlay calls
// see the same replacement without changing the native executable.
extern _Atomic(recomp_func_t*) nm_mac_targets[];
#define NM_MAC_DISPATCH(slot) do { \
    recomp_func_t* nm_target = atomic_load_explicit(&nm_mac_targets[slot], memory_order_acquire); \
    if (nm_target) { nm_target(rdram, ctx); return; } \
} while (0)
#endif

int nm_mac_redirect(recomp_func_t* original, recomp_func_t* target);
void nm_mac_clear_redirects(void);
#ifdef __cplusplus
}
#endif
