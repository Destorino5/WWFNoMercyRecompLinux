#include "library.h"
#include "json/json.hpp"
#include <cctype>
#include <fstream>
#include <numeric>
#include <sstream>
#include <unistd.h>

namespace megamix::library {
namespace {
using Json = nlohmann::json;
constexpr auto configName = "entrances.json";
constexpr std::string_view video[] = {".mp4", ".webm", ".mkv", ".m4v", ".mov", ".avi"};
constexpr std::string_view music[] = {".flac", ".wav", ".ogg", ".opus", ".mp3", ".m4a", ".aac"};
std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
std::string words(std::string s) {
    std::string out = " ";
    for (unsigned char c : lower(s)) {
        if (std::isalnum(c)) {
            if (out.back() != ' ' && bool(std::isdigit(c)) != bool(std::isdigit((unsigned char)out.back())))
                out += ' ';
            out += char(c);
        } else if (out.back() != ' ') out += ' ';
    }
    if (out.back() != ' ') out += ' ';
    return out;
}
bool near(std::string_view a, std::string_view b) {
    if (a.size()<5 || b.size()<4 || a.size()+1<b.size() || b.size()+1<a.size()) return false;
    if (b.size()>a.size()) std::swap(a,b);
    for (size_t i=0;i<b.size();++i) if (a[i]!=b[i]) {
        if (a.size()!=b.size()) return a.substr(i+1)==b.substr(i);
        return a.substr(i+1)==b.substr(i+1) ||
            (i+1<b.size() && a[i]==b[i+1] && a[i+1]==b[i] && a.substr(i+2)==b.substr(i+2));
    }
    return true;
}
struct Candidate {
    const catalogue::Entry* entry = nullptr;
    int score = 0;
};
Candidate match(const fs::path& file) {
    auto name = words(file.stem().string());
    const auto has = [&](std::string_view key) { return name.find(key)!=std::string::npos; };
    bool wcw=has(" wcw ")||has(" 1998 ")||has(" 98 ")||has(" revenge ")||has(" nwo ");
    bool wwf=has(" wwf ")||has(" wwe ")||has(" 2000 ")||has(" no mercy ");
    if (wcw && wwf) return {};
    // Remove common metadata for typo matching, never to break an era tie.
    std::string bare, word;
    std::istringstream stream(name);
    while (stream >> word) {
        static const std::string ignored = " theme music entrance titantron tron video song hd official wwe wwf wcw no mercy revenge ";
        if (ignored.find(" "+word+" ") == std::string::npos && !std::isdigit((unsigned char)word[0]))
            bare += word;
    }
    Candidate best;
    bool tie=false;
    for (auto& w:catalogue::entries) {
        if ((wwf && w.wcw) || (wcw && !w.wcw)) continue;
        std::istringstream aliases(std::string(w.name)+"|"+w.aliases);
        std::string alias;
        int score = 0;
        while (std::getline(aliases,alias,'|')) {
            auto normal = words(alias);
            std::erase(normal,' ');
            if (normal.empty()) continue;
            if (has(words(alias)) || normal==bare)
                score=std::max(score,100+int(normal.size()));
            else if (near(normal,bare)) score=std::max(score,60);
        }
        if (!score) continue;
        // Two different people on one file are ambiguous, even if one
        // happens to have a longer name.
        if (score>=100 && best.score>=100) return {};
        if (score>best.score) {best={&w,score}; tie=false;}
        else if (score==best.score) tie=true;
    }
    return tie ? Candidate{} : best;
}
}
bool playable(const fs::path& p) {
    std::error_code ec;
    return !p.empty() && fs::is_regular_file(p,ec) && fs::file_size(p,ec)>0 && !ec;
}
std::optional<Track> type(const fs::path& file) {
    const auto ext=lower(file.extension().string());
    if (std::find(std::begin(video),std::end(video),ext)!=std::end(video)) return Video;
    if (std::find(std::begin(music),std::end(music),ext)!=std::end(music)) return Music;
    return {};
}

Settings Settings::load(const fs::path& directory) {
    Settings settings;
    auto path = directory/configName;
    std::error_code ec;
    if (!fs::exists(path,ec) && !ec) return settings;
    try {
        auto obj=Json::parse(std::ifstream(path));
        if (obj.at("version")!=1 || !obj.at("assignments").is_object()) throw std::runtime_error("format");
        settings.diagnostics=obj.value("diagnostics",false);
        for (auto& [key,pair]:obj.at("assignments").items()) {
            if (!pair.is_object()) throw std::runtime_error("pair");
            settings.paths.emplace(key, Pair{pair.value("video",""),pair.value("music","")});
        }
    } catch (...) {
        settings = {};
        settings.writable = false;
        std::fprintf(stderr,"[megamix] Cannot read entrances.json. Original left untouched.\n");
    }
    return settings;
}
bool Settings::save(const fs::path& directory) const {
    if (!writable) return false;
    std::error_code ec;
    fs::create_directories(directory,ec);
    if (ec) return false;
    Json obj{{"version",1},{"diagnostics",diagnostics},{"assignments",Json::object()}};
    for (auto& [key,pair]:paths)
        obj["assignments"][key]={{"video",pair[Video].string()},{"music",pair[Music].string()}};
    std::string data;
    try { data=obj.dump(2)+"\n"; } catch (...) { return false; }
    auto tmp=(directory/"entrances.XXXXXX").string();
    int fd=mkstemp(tmp.data());
    if (fd<0) return false;
    auto n=write(fd,data.data(),data.size());
    bool ok=n==ssize_t(data.size()) && fsync(fd)==0;
    if (close(fd)!=0) ok=false;
    if (ok) fs::rename(tmp,directory/configName,ec);
    if (!ok || ec) { fs::remove(tmp,ec); return false; }
    return true;
}

Pair legacy(const fs::path& directory, const catalogue::Entry& w) {
    Pair result{};
    std::string_view slug(w.slug);
    const char* yt=slug=="tazz"?"XXgQaazs1ho":slug=="kane"?"F5oqkXd_-ks":slug=="ddp"?"QxuVYgf5Trk":"";
    for (auto stem : {std::string(w.slug),std::string(yt)}) if (!stem.empty()) {
        for (auto ext:video) if (result[Video].empty() && playable(directory/(stem+std::string(ext))))
            result[Video]=directory/(stem+std::string(ext));
        for (auto ext:music) if (result[Music].empty() && playable(directory/(stem+std::string(ext))))
            result[Music]=directory/(stem+std::string(ext));
    }
    return result;
}
Map effective(const fs::path& directory, const Settings& settings) {
    Map result=settings.paths;
    for (auto& w:catalogue::entries)
        if (!result.contains(w.key())) result.emplace(w.key(),legacy(directory,w));
    return result;
}

Scan scan(const fs::path& folder, const Map& current, std::stop_token cancel) {
    if (cancel.stop_requested()) return {};
    Scan result;
    using Key=std::pair<std::string,Track>;
    std::map<Key,std::vector<fs::path>> choices;
    std::error_code ec;
    fs::recursive_directory_iterator it(folder,fs::directory_options::skip_permission_denied,ec),end;
    if(ec) result.error=true;
    for (;it!=end;it.increment(ec)) {
        if (ec) { result.error=true; break; }
        if (cancel.stop_requested()) return {};
        if (it.depth()>=12) it.disable_recursion_pending();
        const auto& path=it->path();
        auto track=type(path);
        if (!track || !playable(path)) continue;
        const auto candidate=match(path);
        if (!candidate.entry) { result.review.push_back(path); continue; }
        auto key=candidate.entry->key();
        if (auto old=current.find(key); old!=current.end() && !old->second[*track].empty()) {
            ++result.skipped;
            continue;
        }
        choices[{key,*track}].push_back(path);
    }
    if (ec) result.error=true;
    for (auto& [key,files]:choices) {
        if (cancel.stop_requested()) return {};
        if (files.size()==1) {
            result.suggestions[key.first][key.second]=files[0];
            ++result.found;
        } else result.review.insert(result.review.end(),files.begin(),files.end());
    }
    std::sort(result.review.begin(),result.review.end());
    return result;
}
}
