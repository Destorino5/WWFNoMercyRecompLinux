// Drive the Linux mixer without a game, display or physical audio device.
#include "media.h"
#include "panel.h"
#include "stage_movie.h"
#include "link_import.h"
#include "library.h"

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
namespace panel = megamix::panel;
constexpr auto wall = media::Surface::Titantron;
extern "C" int nm_media_voice_volume(const uint8_t*, uint32_t,int);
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
    using megamix::links::videoId;
    assert(videoId("https://youtu.be/QxuVYgf5Trk?si=abc")=="QxuVYgf5Trk");
    assert(videoId("https://www.youtube.com/watch?list=a&v=F5oqkXd_-ks&t=8")=="F5oqkXd_-ks");
    assert(videoId("https://youtube.com.evil/watch?v=F5oqkXd_-ks").empty());
    assert(videoId("https://youtu.be/QxuVYgf5Tr;").empty());
    assert(videoId("file:///etc/hosts").empty());
    namespace reels=megamix::reels;
    auto& reel=reels::player;
    std::vector<uint8_t> palette(32), tile(2048);
    palette[0]=248;
    reel.brands[0]=reels::picture(tile,4,palette);
    assert(reel.brands[0] && reel.brands[0]->rgba[0]==255);
    reel.begin({},nullptr,0,true);
    reel.tick(true);
    assert(!media::frame() && media::frame(wall));
    auto native=panel::render(panel::cacheKey(panel::rawLogo));
    assert(native.size()==640*640*4 && native[0]==255);
    reel.fullscreen=true;
    reel.tick(false);
    assert(media::frame() && !media::frame(wall));
    reel.clear();
    assert(!media::frame() && !media::frame(wall));
    media::init(folder / "empty");
    media::select("tazz", true);
    assert(!pump() && !media::frame());
    media::shutdown();

    media::init(folder);
    media::select("../tazz", true);
    assert(!pump() && !media::frame());
    media::select("tazz", false, true);
    await([] { return pump() && media::frame(wall); });
    assert(!media::frame());
    const auto first = media::frame(wall);
    assert(first->width == 1280 && first->height == 720);
    assert(panel::cacheKey(0x1234) == 0x1234);
    assert(!panel::isMovie(0x1234) && !panel::isMovie(panel::rawLogo));
    assert(panel::render(0x1234).empty());
    const auto firstKey = panel::cacheKey(panel::rawLogo);
    assert(firstKey != panel::rawLogo && panel::isMovie(firstKey));
    media::select("tazz", true, true);
    assert(media::frame() == first && media::frame(wall) == first);
    assert(panel::cacheKey(panel::rawLogo) == firstKey);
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
    megamix::media::themeLevel=36;
    assert(nm_media_voice_volume(memory.data(),voice,128)==128);
    std::memcpy(memory.data()+0x7639c,&handle,4);
    assert(nm_media_voice_volume(memory.data(),voice,128)==144);
    std::memset(memory.data()+0x7639c,0,4);
    megamix::media::themeLevel=128;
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
    media::select("tazz", false, true);
    assert(!media::frame() && pump());
    await([&] { return pump() && media::frame(wall) && media::frame(wall)->index > first->index; });
    const auto secondKey = panel::cacheKey(panel::rawLogo);
    assert(secondKey != firstKey && secondKey != panel::rawLogo);
    // A queued upload still receives its own frame, even after a later cue.
    const auto pixels = panel::render(firstKey);
    assert(pixels.size() == 640 * 640 * 4);
    assert(pixels[0] == 0 && pixels[3] == 255);
    assert(!std::memcmp(&pixels[(320 * 640 + 320) * 4], &first->rgba[(360 * 1280 + 641) * 4], 4));
    assert(!panel::render(secondKey).empty());
    assert(panel::isMovie(firstKey) && panel::isMovie(secondKey));
    media::select("tazz", true);
    assert(media::frame() && !media::frame(wall) && panel::cacheKey(panel::rawLogo) == panel::rawLogo);

    // Video-only clip. No filtering or change to the game's own audio.
    media::select("kane", true);
    await([&] { assert(!pump()); return bool(media::frame()); });
    assert(!nm_media_music_voice(memory.data(), voice));
    assert(media::frame()->rgba[0] > 240 && media::frame()->rgba[1] < 10);

    media::select("kane", false, true);
    const auto red = panel::render(panel::cacheKey(panel::rawLogo));
    assert(red.size() == 640 * 640 * 4);
    assert(red[4*35] == 0 && red[4*36] > 240 && red[4*603] > 240 && red[4*604] == 0);
    assert(!media::frame() && media::frame(wall));

    // DDP and the original roster now share surface selection and clock.
    media::select("ddp", true, true);
    await([] { return pump() && media::frame() && media::frame(wall); });
    assert(media::frame()==media::frame(wall));
    media::select("ddp",false,false);
    assert(!media::frame() && !media::frame(wall));
    assert(panel::cacheKey(panel::rawLogo)==panel::rawLogo);
    assert(pump());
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
    // A manual assignment may live outside the profile. The second track
    // should play over a silent movie. A victory plays only audio.
    megamix::library::Settings settings;
    settings.paths["wwf-2000/rock"]={folder/"kane.webm",folder/"override.wav"};
    const auto mapped=folder/"profile";
    assert(settings.save(mapped));
    media::init(mapped/"media");
    media::select("rock",true,true);
    await([] { return pump() && media::frame() && media::frame(wall); });
    assert(media::frame()->rgba[0]>240 && media::clockTick()>=0);
    media::select("",false);
    media::select("rock",false,false,true);
    await([] { return pump(); });
    assert(!media::movieReady() && !media::frame(wall));
    media::shutdown();
    // A local substitute for the downloader exercises the actual launcher
    // process group, FFmpeg verification, audio extraction and cancellation.
    if (std::getenv("NM_TEST_MKV")) {
        namespace links=megamix::links;
        const auto helper=std::filesystem::absolute("media_import.py");
        const auto downloads=folder/"downloads";
        const auto clip=links::fetch(helper,downloads,"QxuVYgf5Trk",false,{});
        assert(clip.file==downloads/"QxuVYgf5Trk.mkv" && clip.error.empty());
        const auto song=links::fetch(helper,downloads,"QxuVYgf5Trk",true,{});
        assert(song.file==downloads/"QxuVYgf5Trk.flac" && song.error.empty());
        assert(std::filesystem::file_size(song.file)>1024);
        std::stop_source stop;
        const auto start=std::chrono::steady_clock::now();
        std::jthread cancel([&]{ std::this_thread::sleep_for(300ms); stop.request_stop(); });
        const auto interrupted=links::fetch(helper,downloads,"F5oqkXd_-ks",false,stop.get_token());
        assert(interrupted.file.empty() && interrupted.error=="Download stopped.");
        assert(std::chrono::steady_clock::now()-start<3s);
        for (const auto& f : std::filesystem::directory_iterator(downloads))
            assert(f.path()==clip.file || f.path()==song.file);
    }
    std::puts("Megamix media smoke tests passed.");
}
