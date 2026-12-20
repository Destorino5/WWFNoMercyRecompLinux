#pragma once
#include <atomic>
#include <cstdint>
#include <vector>
namespace megamix::display {
// Game and presentation threads only publish counters and immutable snapshots.
// Rml documents and all file dialogs are owned by the UI thread.
inline std::atomic<bool> diagnostics{}, doubled{}, rayTracing{}, openLibrary{};
inline std::atomic<uint64_t> ticks{}, poses{}, presents{}, generated{};
inline void sample(bool extra) {
    ++ticks;
    poses += 1 + unsigned(extra);
}
struct Picture { unsigned width{}, height{}; std::vector<char> rgba; };
inline Picture portrait, arena;
enum Page : unsigned { None, Arenas, Superstars, Versus };
struct Selection {
    unsigned page:3, slot:1, nitro:1, ddp:2, browsing:1, available:1, first:8, second:8;
};
inline std::atomic<Selection> selection{};
}
