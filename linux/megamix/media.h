#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string_view>
#include <vector>

namespace megamix::media {
// Published once per game tick, sampled independently by the host
// PCM mixer and guest sequencer. 128 is unity for both.
inline std::atomic_uint themeLevel{128};
struct Frame {
    int width, height;
    std::uint64_t index;
    std::vector<std::uint8_t> rgba;
};

// Scan the player's directory once. No network access or automatic downloads.
void init(const std::filesystem::path& directory);
void shutdown();
int clockTick();
bool movieReady();

// An empty name stops playback. Changing surfaces preserves the clock so
// the stage video and music continue through the cut back to the walkout.
void select(std::string_view name, bool fullscreen, bool titantron = false, bool audioOnly = false);

// Stereo, interleaved, native-endian s16. The game's contribution has already
// passed through its volume slider. Apply the same slider to the new audio.
void mix(std::int16_t* samples, std::size_t count, std::uint32_t rate,
         float volume, std::uint32_t queued_frames);

// Safe on either presentation or game thread. The pointed-to pixels never
// change. Both surfaces use the same picture at the same audio time.
enum class Surface { Fullscreen, Titantron };
std::shared_ptr<const Frame> frame(Surface surface = Surface::Fullscreen);
} // namespace megamix::media
