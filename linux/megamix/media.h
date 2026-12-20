#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string_view>
#include <vector>

namespace megamix::media {
struct Frame {
    int width, height;
    std::uint64_t index;
    bool fullscreen;
    std::vector<std::uint8_t> rgba;
};

// Scan the player's directory once. No network access or automatic downloads.
void init(const std::filesystem::path& directory);
void shutdown();

// An empty name stops playback. Changing just the fullscreen flag lets the
// entrance music continue through the cut from the video to the walkout.
void select(std::string_view name, bool fullscreen);

// Stereo, interleaved, native-endian s16. The game's contribution has already
// passed through its volume slider. Apply the same slider to the new audio.
void mix(std::int16_t* samples, std::size_t count, std::uint32_t rate,
         float volume, std::uint32_t queued_frames);

// Safe on either presentation or game thread. The pointed-to pixels never
// change. DDP's video is exclusively for the in-world display.
std::shared_ptr<const Frame> frame();
} // namespace megamix::media
