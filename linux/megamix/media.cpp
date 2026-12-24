// Local playback for the Linux port. FFmpeg runs off the game and graphics
// threads. A single clock advances when the game queues audio, so pausing the
// game also pauses a silent film, and 30/60/120 Hz presentation stays in sync.
#include "media.h"
#include "stage_movie.h"
#include "library.h"
#include "display.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <mutex>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#ifdef __APPLE__
#include <crt_externs.h>
#endif
#include <string>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

namespace megamix::media {
namespace {
namespace fs = std::filesystem;
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;
constexpr unsigned sourceRate = 48000;
constexpr unsigned videoRate = 30;
constexpr unsigned samplesPerPicture = sourceRate / videoRate;
constexpr unsigned audioSlots = sourceRate * 2;
constexpr unsigned videoSlots = 6;
struct Stereo { int16_t l, r; };
static_assert(sizeof(Stereo) == 4);

struct Clip {
    std::string name;
    fs::path movie, soundtrack;
};

struct Session {
    explicit Session(const Clip& clip) : source(clip) {}
    const Clip source;
    const Clock::time_point requested = Clock::now();
    std::atomic_bool visible{false}, titantron{false}, cancelled{false}, playingAudio{false};
    std::atomic_bool audioDone{false}, videoDone{false};
    std::array<Stereo, audioSlots> pcm;
    std::array<SharedSlot<const Frame>, videoSlots> pictures;
    std::atomic_uint64_t written{0}, consumed{0}, pictureCount{0}, pictureTarget{0};
    std::atomic_bool started{false};
    // Owned by the serialized game audio callback.
    double position = 0;
    float gain = 0, backing = 1;
};

// No shell, URLs, remote playlists or downloaded executables. Only local,
// regular files selected in the local profile enter the decoder.
class Decoder {
    pid_t pid = -1;
    int pipeFd = -1;
public:
    Decoder() = default;
    Decoder(const Decoder&) = delete;
    Decoder& operator=(const Decoder&) = delete;
    ~Decoder() {
        if (pipeFd >= 0) close(pipeFd);
        if (pid <= 0) return;
        const auto stopped = [this] {
            int ret;
            do { ret = waitpid(pid, nullptr, WNOHANG); } while (ret < 0 && errno == EINTR);
            return ret != 0;
        };
        if (!stopped()) {
            kill(pid, SIGTERM);
            for (int i = 0; i < 10; ++i) {
                if (stopped()) return;
                std::this_thread::sleep_for(5ms);
            }
            kill(pid, SIGKILL);
            while (waitpid(pid, nullptr, 0) < 0 && errno == EINTR) {}
        }
    }

    bool openFile(const fs::path& path, int width = 0, int height = 0) {
        // FFmpeg normally reports a broken pipe on user skip. Keep its own
        // diagnostics opt-in and emit one actionable message on decode failure.
        std::vector<std::string> args{"ffmpeg", "-hide_banner", "-nostdin", "-loglevel",
            std::getenv("NM_MEDIA_LOG") ? "error" : "quiet",
            "-threads", "2", "-filter_threads", "1", "-protocol_whitelist", "file",
            "-format_whitelist", "mov,mp4,m4a,3gp,3g2,mj2,matroska,webm,avi,mp3,wav,ogg,flac,aac",
            "-i", path.string(), "-sn", "-dn", "-threads", "1"};
        if (width) {
            const std::string w = std::to_string(width), h = std::to_string(height);
            // Preserve display aspect including anamorphic sources. A fixed
            // canvas lets the reader reject partial frames without a demuxer.
            auto vf = "fps=fps=" + std::to_string(videoRate) + ":start_time=0,"
                "scale=w='max(2,trunc(min(" + w + "," + h + "*dar)/2)*2)':"
                "h='max(2,trunc(min(" + h + "," + w + "/dar)/2)*2)':flags=bicubic,"
                "setsar=1,pad=" + w + ":" + h + ":(ow-iw)/2:(oh-ih)/2:black,format=rgb24,format=rgba";
            args.insert(args.end(), {"-map", "0:V:0", "-an", "-vf", vf, "-f", "rawvideo", "pipe:1"});
        } else {
            args.insert(args.end(), {"-map", "0:a:0", "-vn", "-ac", "2", "-af",
                "aresample=48000:async=1:first_pts=0", "-f", "s16le", "pipe:1"});
        }
        std::vector<char*> av;
        for (auto& arg : args) av.push_back(arg.data());
        av.push_back(nullptr);
        int fd[2];
#ifdef __APPLE__
        if (pipe(fd) < 0) return false;
        if (fcntl(fd[0], F_SETFD, FD_CLOEXEC) < 0 || fcntl(fd[1], F_SETFD, FD_CLOEXEC) < 0) {
            close(fd[0]);
            close(fd[1]);
            return false;
        }
        char** envp = *_NSGetEnviron();
#else
        if (pipe2(fd, O_CLOEXEC) < 0) return false;
        char** envp = environ;
#endif
        posix_spawn_file_actions_t actions;
        int result = posix_spawn_file_actions_init(&actions);
        if (!result) {
            result = posix_spawn_file_actions_adddup2(&actions, fd[1], STDOUT_FILENO);
            if (!result) result = posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
#if defined(__APPLE__)
            if (!result) result = posix_spawn_file_actions_addclose(&actions, fd[0]);
            if (!result && fd[1] != STDOUT_FILENO) result = posix_spawn_file_actions_addclose(&actions, fd[1]);
#elif defined(__GLIBC__)
#if __GLIBC_PREREQ(2, 34)
            if (!result) result = posix_spawn_file_actions_addclosefrom_np(&actions, 3);
#endif
#endif
            if (!result) result = posix_spawnp(&pid, "ffmpeg", &actions, nullptr, av.data(), envp);
            posix_spawn_file_actions_destroy(&actions);
        }
        close(fd[1]);
        pipeFd = fd[0];
        if (result) {
            pid = -1;
            std::fprintf(stderr, "[megamix] Can't start FFmpeg (%s). Using game media.\n", std::strerror(result));
        }
        return result == 0;
    }

    // Short polling permits immediate cancellation even during probe/decode.
    size_t readBlock(void* dest, size_t count, const Session& s) const {
        size_t n = 0;
        auto deadline = Clock::now() + 4s;
        pollfd pfd{pipeFd, POLLIN, 0};
        while (n != count && !s.cancelled.load() && Clock::now() < deadline) {
            int ready = poll(&pfd, 1, 20);
            if (ready < 0 && errno == EINTR) continue;
            if (ready < 0) break;
            if (!ready) continue;
            ssize_t got = read(pipeFd, static_cast<uint8_t*>(dest) + n, count - n);
            if (got < 0 && errno == EINTR) continue;
            if (got <= 0) break;
            n += size_t(got);
        }
        return n;
    }
};

void readAudio(Session& s) {
    Decoder decoder;
    if (s.source.soundtrack.empty() || !decoder.openFile(s.source.soundtrack)) return;
    uint64_t written = 0;
    std::array<Stereo, 1024> data;
    while (!s.cancelled.load()) {
        if (written + data.size() > s.consumed.load() + audioSlots) {
            std::this_thread::sleep_for(4ms);
            continue;
        }
        size_t n = decoder.readBlock(data.data(), sizeof(data), s) / sizeof(Stereo);
        if (!n) break;
        const size_t offset = written % audioSlots;
        const size_t first = std::min(n, audioSlots - offset);
        std::copy_n(data.begin(), first, s.pcm.begin() + offset);
        std::copy_n(data.begin() + first, n - first, s.pcm.begin());
        written += n;
        s.written.store(written);
        if (n != data.size()) break;
    }
}

void readVideo(Session& s) {
    Decoder decoder;
    constexpr int w = 1280, h = 720;
    if (s.source.movie.empty() || !decoder.openFile(s.source.movie, w, h)) return;
    for (uint64_t i = 0; !s.cancelled.load(); ++i) {
        while (i > s.pictureTarget.load() + 3) {
            if (s.cancelled.load()) return;
            std::this_thread::sleep_for(3ms);
        }
        auto next = std::make_shared<Frame>();
        next->width = w;
        next->height = h;
        next->index = i;
        next->rgba.resize(w * h * 4);
        if (decoder.readBlock(next->rgba.data(), next->rgba.size(), s) != next->rgba.size()) break;
        s.pictures[i % videoSlots].store(std::move(next));
        s.pictureCount.store(i + 1);
    }
}

struct Deck {
    std::vector<Clip> clips;
    SharedSlot<Session> current;
    std::mutex gate;
    std::condition_variable changed;
    std::thread movie, audio;
    bool stopping = true;

    // One worker per output with separate bounded queues. Neither the
    // renderer nor the audio thread waits on FFmpeg or a filesystem read.
    void worker(bool video) {
        std::shared_ptr<Session> s;
        for (;;) {
            {
                std::unique_lock guard(gate);
                changed.wait(guard, [&] { return stopping || s != current.load(); });
                if (stopping) return;
                s = current.load();
            }
            if (!s || s->cancelled.load()) continue;
            try {
                if (video) readVideo(*s); else readAudio(*s);
            } catch (const std::exception& error) {
                std::fprintf(stderr, "[megamix] Decoder stopped: %s\n", error.what());
            }
            if (video) s->videoDone.store(true); else s->audioDone.store(true);
            const bool empty = video ? !s->pictureCount.load() : !s->written.load();
            if (empty && !s->cancelled.load() && (!video || !s->source.movie.empty())) {
                std::fprintf(stderr, "[megamix] %s has no playable %s, using game %s. Set NM_MEDIA_LOG=1 for details.\n",
                    s->source.name.data(), video ? "video" : "audio", video ? "video" : "audio");
            }
        }
    }

    void stop() {
        {
            std::lock_guard guard(gate);
            if (auto old = current.exchange({})) old->cancelled = true;
            stopping = true;
        }
        changed.notify_all();
        if (movie.joinable()) movie.join();
        if (audio.joinable()) audio.join();
    }
    ~Deck() { stop(); }
} player;

} // namespace

void init(const fs::path& directory) {
    player.stop();
    std::error_code ec;
    auto folder = fs::absolute(directory, ec);
    if (ec) return;
    player.clips.clear();
    const auto settings = library::Settings::load(folder.parent_path());
    display::diagnostics = settings.diagnostics || (std::getenv("NM_DIAGNOSTICS") && *std::getenv("NM_DIAGNOSTICS")=='1');
    const auto paths = library::effective(folder,settings);
    for (auto& entry : catalogue::entries) {
        if (!entry.id) continue;
        auto files=library::playbackFiles(paths,entry);
        if (files[0].empty() && files[1].empty()) continue;
        Clip clip{entry.slug,files[0],files[1]};
        player.clips.push_back(clip);
        std::fprintf(stderr, "[megamix] %s video=%s sound=%s\n", clip.name.data(),
                     clip.movie.filename().c_str(), clip.soundtrack.filename().c_str());
    }
    if (!player.clips.empty()) {
        try {
            std::lock_guard guard(player.gate);
            player.stopping = false;
            player.movie = std::thread([] { player.worker(true); });
            player.audio = std::thread([] { player.worker(false); });
        } catch (const std::system_error&) {
            player.stop();
            std::fprintf(stderr, "[megamix] Decoder threads unavailable, retaining game media.\n");
        }
    }
}

void shutdown() { player.stop(); }

void select(std::string_view name, bool fullscreen, bool titantron, bool audioOnly) {
    std::lock_guard guard(player.gate);
    if (player.stopping) return;
    auto old = player.current.load();
    if (!old && name.empty()) return;
    if (old && old->source.name == name) {
        old->visible = fullscreen;
        old->titantron = titantron;
        return;
    }
    std::shared_ptr<Session> next;
    for (const auto& clip : player.clips) {
        if (clip.name == name && !clip.soundtrack.empty()) {
            Clip local=clip;
            if (audioOnly) local.movie.clear();
            next = std::make_shared<Session>(local);
            next->visible = fullscreen;
            next->titantron = titantron;
            break;
        }
    }
    if (old) old->cancelled = true;
    player.current.store(next);
    player.changed.notify_all();
}

int clockTick() {
    auto s=player.current.load();
    if (!s || !s->started.load()) return -1;
    return static_cast<int>(s->pictureTarget.load());
}

bool movieReady() {
    auto s=player.current.load();
    return s && s->pictureCount.load();
}

void mix(int16_t* samples, size_t count, uint32_t rate, float volume, uint32_t queued) {
    auto s = player.current.load();
    if (!s || s->cancelled.load() || !samples || count < 2 || rate < 8000 || rate > 192000) return;
    const auto available = s->written.load();
    const double step = double(sourceRate) / rate;
    const size_t frames = count / 2;
    const double last = s->position + (frames - 1) * step;
    const bool hasAudio = available > static_cast<uint64_t>(last) + 1;
    if (!s->started) {
        const bool soundReady = available >= sourceRate / 20 || s->audioDone.load();
        const bool pictureReady = s->pictureCount.load() || s->videoDone.load();
        if (!(soundReady && pictureReady) && Clock::now() - s->requested < 800ms) return;
        if (!hasAudio && !s->pictureCount.load()) return;
        s->started = true;
        std::fprintf(stderr, "[megamix] Starting %s with %s audio and %s video\n", s->source.name.data(),
                     hasAudio ? "external" : "game", s->pictureCount.load() ? "external" : "game");
    }
    const double heard = std::max(0., s->position - queued * step);
    s->pictureTarget = static_cast<uint64_t>(heard / samplesPerPicture);
    // A gradual start suppresses clicks. The original game voices and crowd
    // remain in the mix. The generated mixer hook filters only the theme.
    // Never mute a whole batch for a truncated packet. Voice synthesis for
    // this buffer already ran before mix(), so the filter arms for the next
    // buffer only when enough PCM is ready for both. Video-only clips and
    // failed decodes always leave the original score alone.
    s->playingAudio = available > static_cast<uint64_t>(last + frames * step) + 1;
    const float target = themeLevel.load(std::memory_order_relaxed)/128.f;
    const float amplitude = std::clamp(volume, 0.f, 1.f) * 0.85f;
    if (hasAudio) {
        for (size_t i = 0; i < frames; ++i) {
            const double cursor = s->position + i * step;
            const uint64_t at = static_cast<uint64_t>(cursor);
            const Stereo a = s->pcm[at % audioSlots], b = s->pcm[(at + 1) % audioSlots];
            const float t = float(cursor - at);
            s->gain = std::min(1.f, s->gain + 1.f / (0.025f * rate));
            s->backing += std::clamp(target-s->backing,-40.f/rate,40.f/rate);
            const auto add = [&](int16_t original, int16_t before, int16_t after) {
                const float out = original + (before + (after - before) * t) * (s->gain * amplitude * s->backing);
                return static_cast<int16_t>(std::clamp(std::lround(out), -32768L, 32767L));
            };
            samples[2 * i] = add(samples[2 * i], a.l, b.l);
            samples[2 * i + 1] = add(samples[2 * i + 1], a.r, b.r);
        }
    } else s->gain = 0;
    s->position += frames * step;
    s->consumed = static_cast<uint64_t>(s->position);
}

std::shared_ptr<const Frame> frame(Surface surface) {
    auto s = player.current.load();
    if (!s || s->source.movie.empty() || (s->videoDone.load() && !s->pictureCount.load()))
        return (surface==Surface::Titantron ? reels::wall : reels::viewer).load();
    if (!s->started.load()) return {};
    if (!(surface == Surface::Titantron ? s->titantron.load() : s->visible.load())) return {};
    const uint64_t count = s->pictureCount.load(), target = s->pictureTarget.load();
    if (target >= count && s->videoDone.load())
        return (surface==Surface::Titantron ? reels::wall : reels::viewer).load();
    if (!count) return {};
    const uint64_t i = std::min(target, count - 1);
    if (target - i > videoRate / 2) return {};
    auto result = s->pictures[i % videoSlots].load();
    if (!result || result->index != i || s->cancelled.load()) return {};
    return result;
}

// USA Rev 1. 80027884 sets voice+9E only for voices matching the handle at
// voice+44. The game stores the music handle at 80043620 or four simultaneous
// handles at 8004850C..18 (80017C64). Leave game memory and SFX voices intact.
extern "C" int nm_media_voice_volume(const uint8_t*, uint32_t, int);
extern "C" int nm_media_music_voice(const uint8_t* ram, uint32_t voice) {
    return nm_media_voice_volume(ram,voice,128)==0;
}

extern "C" int nm_media_voice_volume(const uint8_t* ram, uint32_t voice, int gain) {
    const auto s = player.current.load();
    const auto level=themeLevel.load(std::memory_order_relaxed);
    const bool external=s && s->playingAudio.load() && !s->cancelled.load();
    if ((!external && level==128) || !ram || voice<0x80000000u || voice>0x807fffb8u) return gain;
    auto word = [&](uint32_t offset) {
        uint32_t value;
        std::memcpy(&value, ram + offset, sizeof(value));
        return value;
    };
    const uint32_t handle = word(voice - 0x80000000u + 0x44);
    if (!handle) return gain;
    if (handle==word(0x43620) || handle==word(0x4850c) || handle==word(0x48510) ||
        handle==word(0x48514) || handle==word(0x48518))
        return external ? 0 : gain*int(level)/128;
    // Only the stock raised-arm cheer (cue 48 maps to sample 47).
    // Scale before the game's voice clamp and user volume slider.
    if (level<128 && handle==word(0x76280+4*0x47))
        return gain*(736+int(128-level))/736;
    return gain;
}
} // namespace megamix::media
