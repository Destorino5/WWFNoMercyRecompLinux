// Drive the Linux mixer without a game, display or physical audio device.
#include "media.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <thread>
#include <sys/wait.h>

using namespace std::chrono_literals;
namespace media = megamix::media;
extern "C" int nm_media_music_voice(const uint8_t*, uint32_t);

static std::array<int16_t, 960> input;
static bool pump(float gain = 1.f, uint32_t rate = 48000) {
    input.fill(37);
    media::mix(input.data(), input.size(), rate, gain, 0);
    return std::any_of(input.begin(), input.end(), [](int16_t v) { return v != 37; });
}

template <class Fn> static void await(Fn check) {
    const auto deadline = std::chrono::steady_clock::now() + 8s;
    do {
        if (check()) return;
        std::this_thread::sleep_for(10ms);
    } while (std::chrono::steady_clock::now() < deadline);
    assert(false && "Media timed out");
}

int main(int argc, char** argv) {
    assert(argc == 2 && !media::frame());
    const std::filesystem::path folder = argv[1];
    media::init(folder / "empty");
    media::select("tazz", true);
    assert(!pump() && !media::frame());
    media::shutdown();

    media::init(folder);
    media::select("../tazz", true);
    assert(!pump() && !media::frame());
    media::select("tazz", true);
    await([] { return pump() && media::frame(); });
    const auto first = media::frame();
    assert(first->fullscreen && first->width == 1280 && first->height == 720);
    assert(first->rgba.size() == 1280 * 720 * 4);
    // A 4:3 source remains correctly pillarboxed on our 16:9 canvas.
    const auto* corner = first->rgba.data();
    assert(corner[0] < 6 && corner[1] < 6 && corner[2] < 6 && corner[3] == 255);
    assert(*std::max_element(first->rgba.begin() + 4 * 220, first->rgba.begin() + 4 * 220 + 3) > 30);
    std::this_thread::sleep_for(100ms);
    assert(media::frame() == first);
    assert(!pump(0));
    assert(pump(1, 28800));

    std::vector<uint8_t> memory(0x800000);
    uint32_t handle = 0x50000000, voice = 0x80070000;
    std::memcpy(memory.data() + 0x70044, &handle, 4);
    assert(!nm_media_music_voice(memory.data(), voice));
    std::memcpy(memory.data() + 0x43620, &handle, 4);
    assert(nm_media_music_voice(memory.data(), voice));
    assert(!nm_media_music_voice(memory.data(), 0x807fffff));
    for (uint32_t slot = 0x4850c; slot <= 0x48518; slot += 4) {
        std::memset(memory.data() + 0x43620, 0, 4);
        std::memcpy(memory.data() + slot, &handle, 4);
        assert(nm_media_music_voice(memory.data(), voice));
        std::memset(memory.data() + slot, 0, 4);
    }
    std::memcpy(memory.data() + 0x43620, &handle, 4);
    media::select("tazz", false);
    assert(!media::frame() && pump());
    media::select("tazz", true);
    await([&] { return pump() && media::frame() && media::frame()->index > first->index; });

    // Video-only clip. No filtering or change to the game's own audio.
    media::select("kane", true);
    await([&] { assert(!pump()); return bool(media::frame()); });
    assert(!nm_media_music_voice(memory.data(), voice));
    assert(media::frame()->rgba[0] > 240 && media::frame()->rgba[1] < 10);

    // The DDP clip must never cover the walkout even if misrouted by a caller.
    media::select("ddp", true);
    await([] { return pump() && media::frame(); });
    const auto arena = media::frame();
    assert(!arena->fullscreen && arena->width == 640 && arena->height == 360);
    assert(arena->rgba.size() == 640 * 360 * 4);
    for (int i = 0; i < 240; i++) {
        assert(pump());
        std::this_thread::sleep_for(10ms);
    }
    assert(media::frame() && media::frame()->index > 65);
    media::select("", false);
    assert(!media::frame() && !pump() && !nm_media_music_voice(memory.data(), voice));

    for (int i = 0; i < 6; ++i) {
        media::select("kane", true);
        std::this_thread::sleep_for(5ms);
        media::select("tazz", true);
        std::this_thread::sleep_for(5ms);
    }
    media::shutdown();
    assert(!media::frame() && !pump());
    assert(waitpid(-1, nullptr, WNOHANG) == -1 && errno == ECHILD);

    // A malformed file, a partial audio packet and a missing decoder must
    // never suppress an original voice, alter a sample or paint an overlay.
    const auto fallback = [&](const std::filesystem::path& root) {
        media::init(root);
        media::select("tazz", true);
        for (int i = 0; i < 100; ++i) {
            assert(!media::frame() && !pump() && !nm_media_music_voice(memory.data(), voice));
            std::this_thread::sleep_for(10ms);
        }
        media::shutdown();
        assert(waitpid(-1, nullptr, WNOHANG) == -1 && errno == ECHILD);
    };
    fallback(folder / "broken");
    fallback(folder / "incomplete");
    const std::string oldPath = std::getenv("PATH");
    assert(setenv("PATH", (folder / "empty").c_str(), 1) == 0);
    fallback(folder);

    const auto marker = folder / "probing";
    assert(setenv("PATH", (folder / "fake").c_str(), 1) == 0);
    assert(setenv("NM_MEDIA_TEST_STARTED", marker.c_str(), 1) == 0);
    media::init(folder);
    media::select("tazz", true);
    await([&] { return std::filesystem::exists(marker); });
    assert(!pump() && !media::frame());
    auto skip = std::chrono::steady_clock::now();
    media::select("", false);
    assert(!pump() && !media::frame() && !nm_media_music_voice(memory.data(), voice));
    media::shutdown();
    assert(std::chrono::steady_clock::now() - skip < 2s);
    assert(waitpid(-1, nullptr, WNOHANG) == -1 && errno == ECHILD);
    assert(setenv("PATH", oldPath.c_str(), 1) == 0);
    unsetenv("NM_MEDIA_TEST_STARTED");
    media::init(folder);
    media::select("tazz", true);
    await([] { return pump() && media::frame(); });
    media::shutdown();
    assert(waitpid(-1, nullptr, WNOHANG) == -1 && errno == ECHILD);
    std::puts("Megamix media smoke tests passed.");
}
