#pragma once

#include <atomic>
#include <cmath>
#include <cstdint>

namespace megamix::layers {
// The game, render and presentation threads run independently. A repeated
// VI can point at the same buffer after the next backdrop has overwritten
// it and before the ring and wrestlers have been drawn. Identify that one
// submission, never the buffer alone. N64 colour addresses use 24 bits.
// The pose sampler and renderer consume a cut independently. Do not blend
// through a change of coordinate system or rely on camera-distance heuristics.
// The walk controller and guest draw hooks run on the simulation thread.
// Five complete 39-frame walk cycles align the stride across the door cut.
constexpr unsigned escortTicks=5*39;
// Distance along the hallway in arena units. The local double door is on
// the negative X wall, 180 units off centre. Keep the curve tangent to
// both straight sections so a four-unit walking step stays four units.
constexpr float hallOrigin=1780.f;
struct HallPose { float x,z,turn; };
inline HallPose hallway(unsigned frame) {
    if (frame<50) return {-264.f+4.f*frame,hallOrigin,1.57079633f};
    if (frame>=75) return {0,hallOrigin-64.f-4.f*(frame-75),0};
    float angle=(75-frame)*.062831853f;
    return {-64.f+64.f*std::cos(angle),hallOrigin-64.f+64.f*std::sin(angle),angle};
}
inline int corridorFrame=-1;
inline int cableFrame=-1;
inline std::atomic_bool corridor{false};
inline std::atomic<unsigned> cutSerial{0};
inline std::atomic_bool entrance{false};
inline std::atomic_bool selection{false};
inline std::atomic<uint64_t> backdrop{0};

inline uint64_t stamp(uint64_t workload, uint32_t address) {
    return (workload << 24) | address;
}

inline void rendered(uint64_t workload, uint32_t address, bool firstLayer) {
    backdrop.store(firstLayer && entrance.load(std::memory_order_relaxed)
        ? stamp(workload, address) : 0, std::memory_order_relaxed);
}

inline bool repeatedBackdrop(uint64_t workload, uint32_t address, uint32_t previous) {
    return address && address == previous && entrance.load(std::memory_order_relaxed) &&
           backdrop.load(std::memory_order_relaxed) == stamp(workload, address);
}
}
