#include "mac_dispatch.h"
#include "funcs.h"

static recomp_func_t* const originals[] = {
#include "mac_functions.inc"
};
enum { slot_count = sizeof(originals) / sizeof(originals[0]) };
_Atomic(recomp_func_t*) nm_mac_targets[slot_count];

// Address lookup runs only while loading mods. Game calls index the table directly.
int nm_mac_redirect(recomp_func_t* original, recomp_func_t* target) {
    if (!target || original == target) return 0;
    for (size_t i = 0; i < slot_count; ++i) {
        if (originals[i] == original) {
            atomic_store_explicit(&nm_mac_targets[i], target, memory_order_release);
            return 1;
        }
    }
    return 0;
}

void nm_mac_clear_redirects(void) {
    for (size_t i = 0; i < slot_count; ++i) {
        atomic_store_explicit(&nm_mac_targets[i], NULL, memory_order_release);
    }
}
