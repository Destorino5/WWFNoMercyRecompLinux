#pragma once

#include <chrono>
#include <cstdio>

namespace megamix::display {
// Only the present thread writes these counters. Measure CPU wall time
// without requesting GPU timestamps or introducing another fence.
struct PresentTiming {
    using Clock = std::chrono::steady_clock;
    Clock::time_point mark{};
    unsigned completed{}, skipped{}, held{};
    double idle{}, window{}, workload{}, pace{}, acquire{}, record{}, fence{}, wait{}, present{};

    void start() { mark = Clock::now(); }
    void split(double& total) {
        const auto now = Clock::now();
        total += std::chrono::duration<double, std::milli>(now - mark).count();
        mark = now;
    }

    void report(double seconds, unsigned width, unsigned height, unsigned hz,
                unsigned source, unsigned target, bool presentWait) {
        // A backlog can discard queued work. Charge all time spent in the
        // interval to frames that actually made it through present().
        const double count = completed ? completed : 1;
        std::fprintf(stderr, "[timing] %ux%u %uHz source=%u target=%u presentWait=%d "
                     "fps=%.1f skipped=%u held=%u ms/frame idle=%.2f window=%.2f workload=%.2f "
                     "pace=%.2f acquire=%.2f record=%.2f fence=%.2f wait=%.2f present=%.2f\n",
                     width, height, hz, source, target, int(presentWait), completed / seconds, skipped, held,
                     idle/count, window/count, workload/count, pace/count, acquire/count,
                     record/count, fence/count, wait/count, present/count);
        *this = {};
    }
};
}
