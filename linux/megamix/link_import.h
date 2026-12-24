#pragma once

#include <cerrno>
#include <chrono>
#include <csignal>
#include <filesystem>
#include <spawn.h>
#include <stop_token>
#include <string>
#include <string_view>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

namespace megamix::links {
namespace fs = std::filesystem;
inline std::string videoId(std::string_view url) {
    constexpr auto space=" \t\r\n";
    const auto start=url.find_first_not_of(space);
    if (start==url.npos || url.size()>4096) return {};
    url=url.substr(start,url.find_last_not_of(space)-start+1);
    if (!url.starts_with("https://") || url.find_first_of(space)!=url.npos) return {};
    url.remove_prefix(8);
    auto cut=url.find('/');
    if (cut==url.npos) return {};
    auto host=url.substr(0,cut), path=url.substr(cut+1);
    path=path.substr(0,path.find('#'));
    if (host=="youtube.com" || host=="www.youtube.com" || host=="m.youtube.com" || host=="music.youtube.com") {
        if (path.starts_with("watch?")) {
            path.remove_prefix(6);
            while (!path.starts_with("v=")) {
                auto next=path.find('&');
                if (next==path.npos) return {};
                path.remove_prefix(next+1);
            }
            path.remove_prefix(2);
        } else if (path.starts_with("shorts/")) path.remove_prefix(7);
        else if (path.starts_with("embed/")) path.remove_prefix(6);
        else return {};
    } else if (host!="youtu.be") return {};
    auto id=path.substr(0,path.find_first_of("&?"));
    if (id.size()!=11 || id.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_-")!=id.npos) return {};
    return std::string(id);
}

// Run the same installer as the command line. Only a validated ID reaches
// the helper, never the clipboard, a shell, cookies or playlist options.
struct Result { fs::path file; std::string error; };
#if !defined(__APPLE__)
inline Result fetch(fs::path helper, fs::path directory, std::string id, bool music, std::stop_token stop) {
    using namespace std::chrono_literals;
    if (id.empty() || videoId("https://youtu.be/"+id)!=id || !fs::is_regular_file(helper))
        return {{},"Keep media_import.py beside the game to import links."};
    if (stop.stop_requested()) return {};
    fs::create_directories(directory);
    auto target=directory/(id+(music?".flac":".mkv"));
    if (fs::is_regular_file(target) && fs::file_size(target)) return {target,{}};
    auto pattern=(directory/".download-XXXXXX").string();
    if (!mkdtemp(pattern.data())) return {{},"Cannot create a download folder."};
    struct Incoming {
        fs::path dir;
        ~Incoming() { std::error_code ec; fs::remove_all(dir,ec); }
    } incoming{pattern};
    std::string python="python3", opt="-I", mode=music?"--stage-music":"--stage-clip", script=helper.string();
    char* args[]={python.data(),opt.data(),script.data(),mode.data(),id.data(),pattern.data(),nullptr};
    posix_spawnattr_t attr;
    pid_t pid;
    if (posix_spawnattr_init(&attr)!=0) return {{},"Cannot start importer."};
    const bool ok=posix_spawnattr_setflags(&attr,POSIX_SPAWN_SETPGROUP)==0 &&
        posix_spawnattr_setpgroup(&attr,0)==0 &&
        posix_spawnp(&pid,args[0],nullptr,&attr,args,environ)==0;
    posix_spawnattr_destroy(&attr);
    if (!ok) return {{},"Cannot start Python 3. Check your PATH."};
    const auto expires=std::chrono::steady_clock::now()+12min;
    int status=0;
    for (;;) {
        auto rc=waitpid(pid,&status,WNOHANG);
        if (rc==pid) break;
        if (rc<0 && errno!=EINTR) return {{},"Importer stopped unexpectedly."};
        if (stop.stop_requested() || std::chrono::steady_clock::now()>expires) {
            kill(-pid,SIGKILL);
            while (waitpid(pid,&status,0)<0 && errno==EINTR) {}
            return {{},"Download stopped."};
        }
        std::this_thread::sleep_for(50ms);
    }
    if (stop.stop_requested()) return {};
    if (WIFEXITED(status) && WEXITSTATUS(status)==3)
        return {{},"Install yt-dlp and FFmpeg to use links. Local files still work."};
    const auto clip=incoming.dir/(music?"clip.flac":"clip.mkv");
    if (!WIFEXITED(status) || WEXITSTATUS(status)!=0 || !fs::is_regular_file(clip) || !fs::file_size(clip))
        return {{},"Could not get this video. Try a local copy."};
    fs::create_hard_link(clip,target);
    return {target,{}};
}
#endif
}
