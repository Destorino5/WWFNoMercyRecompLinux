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
struct Selection { bool arena, browsing; };
inline std::atomic<Selection> selection{};
}
