#pragma once
#include "catalogue.h"
#include <array>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <stop_token>
#include <vector>

namespace megamix::library {
namespace fs = std::filesystem;
enum Track { Video, Music };
using Pair = std::array<fs::path,2>;
using Map = std::map<std::string,Pair>;
// Resolve at playback only. A member never owns a copy of a group assignment.
Pair playbackFiles(const Map&,const catalogue::Entry&);
struct SaveResult {
    bool saved = false;
    unsigned unavailable = 0;
    fs::path failedFile;
    explicit operator bool() const { return saved; }
};
struct Settings {
    Map paths;
    bool writable = true;
    bool diagnostics = false;
    bool copyMedia = false;
    SaveResult save(const fs::path& directory, std::stop_token stop = {}) const;
    static Settings load(const fs::path& directory);
private:
    bool writeConfig(const fs::path& directory, const Map& applied) const;
};
struct Scan {
    Map suggestions;
    std::vector<fs::path> review;
    unsigned skipped = 0, found = 0;
    bool error = false;
};
bool playable(const fs::path& p);
std::optional<Track> type(const fs::path& file);
Scan scan(const fs::path& folder, const Map& current, std::stop_token cancel = {});
Pair legacy(const fs::path& directory, const catalogue::Entry& w);
Map effective(const fs::path& directory, const Settings& settings);
}
