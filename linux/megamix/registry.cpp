#include "entrance_frame.h"
#include "registry.h"
#include "roster.h"
#include "catalogue.h"
#include "display.h"
#include "librecomp/game.hpp"
#include "venue.h"
#include "revenge_files.h"
#include "revenge_music.h"
#include "native60.h"
#include "native60_timing.h"
#include "walk.h"
#include "cue.h"
#include "media.h"
#include "stage_movie.h"
#include "nitro.h"
#include "pyro.h"
#include "revenge.h"
#include "session.h"
#include "rom_input.h"
#include "xxHash/xxh3.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <optional>
#include <utility>
#include <unistd.h>
#include <sys/random.h>

// Provided by the Linux PI adapter. Only the verified, local donor
// passed to registerDonor can populate this window.
namespace recomp { void mount_rom_window(uint32_t, const uint8_t*, size_t); }

namespace fs = std::filesystem;
namespace megamix {
namespace {
constexpr size_t donorSize = 16u << 20;
constexpr uint64_t revengeUS = 0x55F2CF93CC859D57ull;
Card selected = raw;
bool active = false;
bool launched = false;
bool picker = false;
unsigned entrant = 4;
bool installed = false;
enum class Music { None, RunIn, Victory };
Music matchMusic = Music::None;
music::Score score;
uint32_t themeSeed=0, themeIdentity=0;
// The menu's four opening wrestlers are only valid for match setup and
// full entrances. Mid-match replacements and story actors have their own IDs.
uint8_t* matchRam = nullptr;
void endMatchMusic() {
    if (matchMusic == Music::None) return;
    media::select("",false);
    matchMusic=Music::None;
    themeIdentity=0;
}

fs::path donorFile(const fs::path& profile) { return profile/"megamix"/"wcw.revenge.us.z64"; }

std::vector<uint8_t> donorBytes(const fs::path& file) {
    auto data = nomercy::read_rom(file, donorSize);
    if (data.size() != donorSize) return {};
    if (data[0] == 0x37 && data[1] == 0x80) {
        for (size_t i=0; i<data.size(); i+=2) std::swap(data[i], data[i+1]);
    } else if (data[0] == 0x40 && data[1] == 0x12) {
        for (size_t i=0; i<data.size(); i+=4) {
            std::swap(data[i],data[i+3]);
            std::swap(data[i+1],data[i+2]);
        }
    }
    if (XXH3_64bits(data.data(), data.size()) != revengeUS) return {};
    return data;
}

// Read the selectable artwork directly from the installed donor.
display::Picture decode(revenge::Bytes rom, unsigned palette, unsigned image) {
    const auto colors=revenge::file(rom,palette), tex=revenge::file(rom,image);
    const bool ci8=colors.size()==512;
    if (tex.size()<8 || (!ci8 && colors.size()!=32)) return {};
    display::Picture out{unsigned(tex[0])+1,unsigned(tex[1])+1,{}};
    if (tex.size()<8+(out.width*out.height+(ci8?0:1))/(ci8?1:2)) return {};
    for (unsigned i=0;i<out.width*out.height;i++) {
        auto value=tex[8+i/(ci8?1:2)];
        auto color=revenge::u16(colors,2*(ci8?value:(i%2?value&15:value>>4)));
        for (unsigned bit:{11,6,1}) out.rgba.push_back(char(((color>>bit)&31)*255/31));
        out.rgba.push_back(char(255));
    }
    return out;
}

// Randomise once per installation. An unreadable or read-only profile
// falls back to a stable roster-only mapping. Never edit the user's media map.
uint32_t scoreSeed(const fs::path& profile) {
    const auto path=profile/"megamix"/"revenge-music.seed";
    auto readSeed=[&] {
        uint32_t value=0;
        return std::ifstream(path)>>value ? value : 0u;
    };
    std::error_code ec;
    if (fs::exists(path,ec)) return readSeed();
    uint32_t value;
#if defined(__APPLE__)
    if (getentropy(&value, sizeof value)) return 0;
#else
    if (getrandom(&value,sizeof value,GRND_NONBLOCK)!=sizeof value) return 0;
#endif
    if (auto out=std::fopen(path.c_str(),"wx")) {
        std::fprintf(out,"%u\n",value);
        std::fclose(out);
    }
    return readSeed();
}

bool registerDonor(const std::vector<uint8_t>& donor,const fs::path& profile) {
    if (donor.empty()) return false;
    // No exhibition can run with a partially installed import.
    installed = loadRevengeDdp(donor) && initNitro(donor);
    if (installed) {
        score.load(donor);
        const auto wave=music::waveData(donor);
        recomp::mount_rom_window(music::waveBase,wave.data(),wave.size());
        themeSeed=scoreSeed(profile);
        display::portrait=decode(donor,0xa95,0xa97);
        roster::loadPortrait(donor);
        for (auto mark:{reels::Brand::Wcw,reels::Brand::Nwo,reels::Brand::Wolfpac})
            reels::player.brands[unsigned(mark)]=reels::emblem(donor,mark);
    }
    return installed;
}

template<class T> void put(uint8_t* ram, unsigned off, T value) {
    static_assert(sizeof(T)==1 || sizeof(T)==2 || sizeof(T)==4);
    std::memcpy(ram + (off ^ (4-sizeof(T))), &value, sizeof(T));
}
template<class T> T get(const uint8_t* ram, unsigned off) {
    T v;
    std::memcpy(&v,ram + (off ^ (4-sizeof(T))),sizeof(T));
    return v;
}

void name(uint8_t* ram, unsigned addr, std::string_view value, unsigned capacity) {
    for (unsigned i=0; i<capacity; ++i)
        put<uint8_t>(ram, addr+i, i<value.size() ? value[i] : 0);
}
} // namespace

bool importDonor(const fs::path& profile, const fs::path& path) {
    const auto data = donorBytes(path);
    if (data.empty()) return false;
    const auto dest = donorFile(profile);
    std::error_code ec;
    fs::create_directories(dest.parent_path(),ec);
    if (ec) return false;
    if (fs::exists(dest,ec)) return registerDonor(donorBytes(dest),profile);
    // Write a complete validated image before publishing it. Never truncate
    // an existing file or the input archive, even if paths coincide.
    std::string temp = dest.string()+".XXXXXX";
    int fd = mkstemp(temp.data());
    if (fd<0) return false;
    auto f = fdopen(fd,"wb");
    if (!f) { close(fd); std::remove(temp.c_str()); return false; }
    const bool ok = std::fwrite(data.data(),1,data.size(),f)==data.size();
    const bool closed = std::fclose(f)==0;
    if (ok && closed) fs::create_hard_link(temp,dest,ec);
    std::remove(temp.c_str());
    return ok && closed && !ec && registerDonor(data,profile);
}

bool parse(std::string_view arg, Card& out) {
    if (arg=="raw") { out=raw; return true; }
    if (arg=="nitro") { out=nitro; return true; }
    auto fighter=[](std::string_view v) -> std::optional<Wrestler> {
        if (v=="rock") return Wrestler::Rock;
        if (v=="original2" || v=="original3" || v=="original7")
            return static_cast<Wrestler>(0xe00+v.back()-'0');
        if (v=="ddp") return Wrestler::Ddp;
        if (v=="kane") return Wrestler::Kane;
        if (v=="tazz") return Wrestler::Tazz;
        for (unsigned i=0;i<alternates::count;++i)
            if (v==alternates::people[i].slug) return static_cast<Wrestler>(alternates::first+i);
        for (auto& w:catalogue::entries)
            if (w.id && (w.attire & 1) && v==w.slug) return static_cast<Wrestler>(w.id);
        return {};
    };
    const auto i=arg.find(','), j=arg.rfind(',');
    if (i==j) return false;
    unsigned types[2]{};
    auto entrant=[&](std::string_view name,unsigned player) {
        if (name.size()>2 && name[name.size()-2]==':' && name.back()>='1' && name.back()<='4') {
            types[player]=name.back()-'1';
            name.remove_suffix(2);
        }
        return fighter(name);
    };
    auto first=entrant(arg.substr(0,i),0), second=entrant(arg.substr(i+1,j-i-1),1);
    if (!first || !second || first==second) return false;
    const auto arena=arg.substr(j+1);
    if (arena=="raw") { out={*first,*second,Venue::Raw,types[0],types[1]}; return true; }
    for (const auto& event:venue::events) {
        if (arena==event.slug) { out={*first,*second,event.key,types[0],types[1]}; return true; }
    }
    return false;
}

bool choose(Card card, const fs::path& profile, const fs::path& path) {
    if (!path.empty() && !importDonor(profile,path)) return false;
    if (card.needsDonor() && !installed && !registerDonor(donorBytes(donorFile(profile)),profile)) return false;
    selected=card;
    privateExhibition = true;
    if (installed) roster::begin();
    std::fprintf(stderr,"[megamix] Exhibition %08x vs %08x, arena %08x\n",
                 unsigned(card.first),unsigned(card.second),unsigned(card.venue));
    return true;
}

void openExhibition() {
    launched=true;
    picker=true;
    selected=raw;
    std::fprintf(stderr,"[megamix] AKI Megamix menus enabled\n");
}

void menus(uint8_t* ram) {
    roster::update(ram);
    const unsigned screen=get<uint16_t>(ram,0x457a4);
    if (screen!=0x2a) {
        pyro::graveMist(false);
        endMatchMusic();
        finishEntrance();
    }
    if (screen==0 || screen==2 || screen==7 || screen==6) {
        active=false;
        venue::reset();
        return;
    }
    matchRam=ram;
    if (screen==5 || screen==0x1a || screen==0x1b) active=false;
    // The PPV opening pan (28) loads the arena before the VS screen.
    if (screen==0x19 || screen==0x28 || screen==0x2a) {
        const bool wasNitro=isNitro();
        selected.venue=venue::selected(get<uint8_t>(ram,0xbd5a0));
        active=true;
        // Restoring a PPV can skip the venue selector.
        if (!wasNitro && isNitro()) initNitroLocal(recomp::get_rom());
    }
}

extern "C" int nm_venue_enabled() {
    return picker && installed;
}

extern "C" unsigned nm_venue_open(uint8_t* ram, unsigned cursor, unsigned unlocked) {
    if (!nm_venue_enabled() || !initNitroLocal(recomp::get_rom())) return cursor;
    return venue::open(ram,cursor,unlocked);
}

bool isDdp(unsigned slot) {
    if (!installed || !matchRam || slot>=4) return false;
    // Championship fills this list for each scripted entrance. A saved
    // chapter can go straight there without passing a match setup screen.
    const auto screen=get<uint16_t>(matchRam,0x457a4);
    return (active || screen==0x17 || screen==0x18) &&
           roster::imported(get<uint32_t>(matchRam,0xa4038+4*slot));
}
bool usesDdpMoves(unsigned player) {
    return active && installed && roster::imported(roster::commandOwner(matchRam,player));
}
unsigned importModel(const uint8_t* ram, unsigned actor) {
    if (entrant<4) return roster::edition(get<uint32_t>(ram,0xa4038+4*entrant));
    if (roster::preview(actor)) return roster::edition(get<uint32_t>(ram,0x1064b0+4*actor));
    return roster::edition(roster::model(ram,actor).id);
}
unsigned importMoves(unsigned player) {
    return roster::edition(roster::commandOwner(matchRam,player));
}
bool isSuperBrawl() { return active && selected.venue==Venue::SuperBrawl; }
bool isStarrcade() { return active && selected.venue==Venue::Starrcade; }
bool isBash() { return active && selected.venue==Venue::Bash; }
bool isSouledOut() { return active && selected.venue==Venue::SouledOut; }
bool isHavoc() { return active && selected.venue==Venue::Havoc; }
bool isNitro() { return active && venue::nitro(selected.venue); }
bool drawDdp(unsigned actor) {
    if (!installed || !matchRam || actor >= 4) return false;
    if (entrant<4) return actor==0 && isDdp(entrant);
    if (roster::preview(actor)) return true;
    return roster::imported(roster::model(matchRam,actor).id);
}
unsigned ddpAttire(const uint8_t* ram, unsigned actor) {
    if (entrant<4) return get<uint32_t>(ram,0xa8958+4*entrant) & 3;
    if (!roster::preview(actor)) return roster::model(ram,actor).attire;
    // The preview request pairs 1064B0 with flags at 106660 (8010B400).
    // Its low two bits belong to this actor, even while choosing CPU #3.
    return get<uint32_t>(ram,0x106660+4*actor) & 3;
}

void finishEntrance() {
    if (entrant!=4) {
        nm_entrance_phase(0);
        themeIdentity=0;
        reels::player.clear();
        media::select("",false);
        pyro::setWalkLight(false);
        cue::clear(matchRam);
    }
    entrant=4;
}
} // namespace megamix

extern "C" void nm_megamix_intro(uint8_t* ram) {
    using namespace megamix;
    if (privateExhibition && (!launched || picker) && !get<int32_t>(ram,0x457a0) &&
        !get<int32_t>(ram,0xa872c) && get<int32_t>(ram,0x15c8e4))
        put<int32_t>(ram,0x457a0,1);
}

// Use Exhibition's own match setup on the game thread. Only temporary
// contestant records live in the guest. No new ID is narrowed to a CAW or
// used as an index into the ROM's wrestler or arena tables.
extern "C" void func_8000B60C(uint8_t*,recomp_context*);
extern "C" uint32_t nm_roster_index(uint32_t);
extern "C" uint32_t nm_roster_record(uint8_t*,uint32_t,int);
extern "C" int nm_megamix_card(uint8_t* ram,const recomp_context* ctx) {
    using namespace megamix;
    const unsigned screen=get<uint16_t>(ram,0x457a4);
    if (screen==0x19 || screen==0x2a) initSurvivorScreen(recomp::get_rom());
    nomercy::storyScene = nomercy::storyScreen(screen);
    nomercy::matchupScene = screen==0x19;
    layers::selection = screen==0x19 || screen==0x1a || screen==0x1b;
    if (!privateExhibition) return 0;
    if (picker) {
        menus(ram);
        return 0;
    }
    if (launched) {
        if (get<uint16_t>(ram,0x457a4)!=0x2a) endMatchMusic();
        // Keep the card for a direct rematch. Disarm it on return to setup.
        if (active && get<uint16_t>(ram,0x457a4)<=7) {
            finishEntrance();
            roster::pyroGuests(false);
            active=false;
        }
        return 0;
    }
    if (get<uint16_t>(ram,0x457a4)!=0 || get<int32_t>(ram,0x457a0)!=0) return 0;
    matchRam=ram;
    active=launched=true;
    if (roster::pyroGuest(unsigned(selected.first)) || roster::pyroGuest(unsigned(selected.second))) {
        // The resident factory decoder drops its temporary clothing bank
        // after startup. Read the blank CAW directly from the local image.
        const auto rom=recomp::get_rom();
        const auto kit=reels::localFile(rom,1);
        const auto moves=reels::localFile(rom,0x28c);
        const auto stats=reels::localFile(rom,0x28b);
        if (kit.size()<257*38 || moves.size()!=184 || stats.size()!=32) {
            std::fprintf(stderr,"[megamix] Could not load the default CAW\n");
            active=privateExhibition=false;
            return 0;
        }
        roster::pyroGuests(true);
        for (unsigned id : {unsigned(selected.first),unsigned(selected.second)}) {
            if (!roster::pyroGuest(id)) continue;
            const auto index=nm_roster_index(id);
            const auto profile=nm_roster_record(ram,index,0);
            const unsigned p=profile-0x80000000;
            const auto commands=nm_roster_record(ram,index,1)-0x80000000;
            // Use spare space in this temporary record for the packed kit.
            // The user's CAW banks are never a source or destination.
            for (unsigned i=0;i<38;++i) put<uint8_t>(ram,p+300+i,kit[256*38+i]);
            for (unsigned i=0;i<184;++i) put<uint8_t>(ram,commands+i,moves[i]);
            for (unsigned i=0;i<32;++i) put<uint8_t>(ram,commands+184+i,stats[i]);
            auto args=*ctx;
            args.r4=int32_t(profile); args.r5=int32_t(profile+300);
            func_8000B60C(ram,&args);
            put<uint16_t>(ram,p+0x48,140);
            put<uint8_t>(ram,p+0x4a,15);
            put<uint8_t>(ram,p+0x4c,0);
            const auto label="ORIGINAL "+std::to_string(id&15);
            name(ram,p,label,21);
            name(ram,p+21,"PYRO "+std::to_string(id&15),11);
            put<uint8_t>(ram,p+0x4b,0x32+(id&15));
            std::fprintf(stderr,"[megamix] Temporary CAW %s, theme %02x\n",
                         label.c_str(),get<uint8_t>(ram,p+0x4b));
        }
    }
    if (isNitro()) initNitroLocal(recomp::get_rom());
    put<uint32_t>(ram,0xa957c,1);   // singles
    put<uint16_t>(ram,0x457a4,0x2a); // launch match
    put<uint16_t>(ram,0x457a6,0x1b); // previous screen, player selection
    put<uint16_t>(ram,0xa9582,2);
    put<uint16_t>(ram,0xa9588,2);
    put<int32_t>(ram,0xaa084,-1); // non-title exhibition
    for (unsigned i=0;i<4;++i) {
        const auto who = i==0 ? selected.first : selected.second;
        const int32_t rig = i>=2 ? -1 : int32_t(roster::participant(who));
        const int32_t pad = i==0 ? 1 : i==1 ? 0 : -1;
        put<int32_t>(ram,0xa4038+i*4,rig);
        put<int32_t>(ram,0xa6028+i*4,pad);
        const int type=i==0 ? int(selected.firstType) : i==1 ? int(selected.secondType) : -1;
        put<int32_t>(ram,0xa8958+i*4,type);
        put<int16_t>(ram,0xa95a0+i*12,rig);
        put<int8_t>(ram,0xa95a2+i*12,type);
        put<int8_t>(ram,0xa95a3+i*12,i==0 ? 1 : 0);
    }
    return 1;
}

extern "C" void nm_megamix_after_menu(uint8_t* ram) {
    if (megamix::picker) megamix::menus(ram);
}
extern "C" void nm_megamix_customise(uint8_t* ram) {
    using namespace megamix;
    if (!active) return;
    for (unsigned i=0;i<4;++i) if (isDdp(i)) {
        const unsigned record=0x97fe0+i*0x114;
        const unsigned id = get<uint32_t>(ram,0xa4038+4*i);
        const unsigned type=get<uint32_t>(ram,0xa8958+4*i);
        name(ram,record+0xdc,roster::displayName(id,false,type),21);
        name(ram,record+0xf1,roster::displayName(id,true,type),9);
    }
}

extern "C" uint32_t nm_megamix_entrance_name(uint32_t original, int primary) {
    using namespace megamix;
    if (!isDdp(entrant)) return original;
    // Keep the native truss and font. Use the end of the always-terminated
    // long name as an empty nickname so the guest skips its second draw.
    const auto record=0x80097fe0u+0x114u*entrant;
    if (!primary) return record+0xdc+20;
    return record+(roster::edition(get<uint32_t>(matchRam,0xa4038+4*entrant))==0 ? 0xf1 : 0xdc);
}

extern "C" void func_8000BBD0(uint8_t*,recomp_context*);
extern "C" void nm_megamix_entrance(uint8_t* ram, unsigned player, unsigned id, unsigned phase,
                                      unsigned tick, unsigned venue, const recomp_context* ctx) {
    using namespace megamix;
    if (!phase || player>=4) { finishEntrance(); return; }
    endMatchMusic();
    if (phase==3 && !tick) cue::clear(ram);
    entrant=player;
    const Wrestler who = roster::resolve(isDdp(player) ? get<uint32_t>(ram,0xa4038+4*player) : id);
    const auto* entry=catalogue::lookup(unsigned(who),get<uint32_t>(ram,0xa8958+4*player));
    themeIdentity=entry && entry->wcw ? id : 0;
    const bool kane=who==Wrestler::Kane, tazz=who==Wrestler::Tazz;
    // Rev 1 reads the merged controller press edges here for A/B and Start.
    // Z changes only the viewer. Keep the same audio and picture queues,
    // including during the native movie state's one-tick exit.
    auto& reel=reels::player;
    if (phase==3 && !tick) {
        // 8010C998 follows the roll selected by the attire, including
        // alternate gimmicks which share an underlying wrestler ID.
        if (who==Wrestler::Goldberg) loadBackstage(recomp::get_rom());
        if (id==0x101) prepareEntranceActions(recomp::get_rom());
        unsigned roll=0;
        if (!entry || !entry->wcw) {
            auto args=*ctx;
            args.r4=id;
            args.r5=get<uint32_t>(ram,0xa8958+4*player);
            func_8000BBD0(ram,&args);
            roll=unsigned(args.r2);
        }
        const auto script=roll<58 ? get<uint32_t>(ram,0xf50cc+roll*12) : 0;
        reel.begin(recomp::get_rom(),ram,script,entry && entry->wcw,
                   entry ? entry->affiliation : reels::Brand::Wcw);
        std::fprintf(stderr,"[megamix] Native reel %u (%zu cues)\n",roll,reel.sequence.size());
    }
    bool& viewer=reel.fullscreen;
    if (phase > 5) viewer = false;
    const bool toggle = phase <= 5 && (get<uint16_t>(ram,0x10663e) & 0x2000);
    if (toggle) viewer = !viewer;
    const bool panel = isStarrcade() || isBash() || isSouledOut() || (!isNitro() && (venue <= 5 || venue == 7));
    reel.tick(panel);
    pyro::setWalkLight(phase==6 || phase==7);
    if (!tick || toggle) {
        // A manager follows in the adjacent match actor record.
        const bool solo = !get<uint32_t>(ram,0x106370);
        const auto primary=get<uint32_t>(ram,0x106128);
        const bool pair = id==0x101 && get<uint32_t>(ram,0x106370)==0xffffffff &&
            primary>=0x80001000 && primary<0x807ff000 &&
            get<uint16_t>(ram,primary-0x80000000+0x318+0x264)==0x702;
        nm_entrance_phase(solo || pair ? phase : 0);
        const char* clip = entry ? entry->slug : "";
        media::select(clip, viewer, panel);
        if (toggle) std::fprintf(stderr,"[megamix] Stage viewer %s at audio tick %d\n",
                                 viewer ? "on" : "off",media::clockTick());
        std::fprintf(stderr,"[megamix] Entrance P%u id=%08x phase=%u venue=%08x clip=%s\n",
                     player+1,unsigned(who),phase,isNitro()?unsigned(selected.venue):venue,clip);
    }
    const bool dudley = who==Wrestler::DVon || who==Wrestler::BuhBuhRay;
    const uint32_t effect = kane ? pyro::kKane : tazz ? pyro::kTazz :
                            dudley && phase==3 ? pyro::kDudleySky :
                            who==Wrestler::Ddp ? pyro::kDiamond :
                            who==Wrestler::Glacier ? pyro::kGlacier :
                            who==Wrestler::Booker ? pyro::kBooker :
                            who==Wrestler::Goldberg ? pyro::kGoldberg :
                            id==0x101 ? pyro::kWater : 0;
    cue::update(ram,ctx,effect,phase,tick,flatAisle(venue,isNitro()),
                effect==pyro::kGlacier ? nm_walk_snow_frame() : effect==pyro::kWater ? nm_walk_water_frame(ram) : nm_walk_diamond_frame(ram),
                isNitro() && (effect==pyro::kGlacier || effect==pyro::kBooker || effect==pyro::kGoldberg || effect==pyro::kDiamond) ? 10u : venue);
}

// Only 8011E128, the run-in floor probe, uses this predicate. Keep the
// slide, apron height and playable stage collision under game control.
extern "C" int nm_flat_aisle(const uint8_t* ram) {
    using namespace megamix;
    return flatAisle(get<uint8_t>(ram,0xbd5a0),isNitro()) &&
           get<uint16_t>(ram,0x7d798)==0 && get<uint32_t>(ram,0x159628)<10;
}

extern "C" void nm_runin_end() {
    megamix::endMatchMusic();
}

// 800E22D8 selects the theme before loading a new model. Its negative
// request releases the runner, but the music continues until 800DA148
// switches back to the match track. Unloading the match also ends it.
namespace {
void playMatchTheme(unsigned id, unsigned attire, megamix::Music event) {
    using namespace megamix;
    endMatchMusic();
    const auto* entry = catalogue::lookup(unsigned(roster::resolve(id)),attire);
    if (!entry) return;
    themeIdentity=entry->wcw ? id : 0;
    media::select(entry->slug,false,false,true);
    matchMusic=event;
    std::fprintf(stderr,"[megamix] %s id=%04x type=%u clip=%s\n",
                 event==Music::Victory ? "Victory" : "Run-in",id,(attire&3)+1,entry->slug);
}
}

extern "C" void nm_runin_theme(uint32_t id, uint32_t attire) {
    if (megamix::active) playMatchTheme(id,attire,megamix::Music::RunIn);
}

extern "C" int nm_victory_theme(uint32_t id, uint32_t attire) {
    using namespace megamix;
    if (!active) return 0;
    // 800DA0F4 polls this choice every tick through the entire replay.
    if (matchMusic!=Music::Victory) playMatchTheme(id,attire,Music::Victory);
    // Use the neutral result request for an imported biography. Its
    // Revenge fallback replaces that request in the music dispatcher.
    return installed && roster::imported(id);
}

// USA Rev 1 guest music API. Use the regular music handle, so a stock
// fade, skip or follow-up entrant releases all channels together.
extern "C" void func_80027AD8(uint8_t*,recomp_context*);
extern "C" void func_80027B14(uint8_t*,recomp_context*);
extern "C" void func_80003754(uint8_t*,recomp_context*);
extern "C" void func_800039BC(uint8_t*,recomp_context*);

extern "C" int nm_revenge_request(unsigned request) {
    using namespace megamix;
    return themeIdentity && installed && (request==0x16 || (request>=0x18 && request<0x50));
}

extern "C" int nm_revenge_play(uint8_t* ram,recomp_context* ctx,unsigned request) {
    using namespace megamix;
    if (!nm_revenge_request(request)) return 0;
    // 80003754 exits early when disabled. Never leave a one-shot pointer
    // override pending for the next game sequence in that case.
    if (get<uint16_t>(ram,0x43626)) return 1;
    // The bank and each sequence are relocated in place by the guest.
    // Keep them independent of its reusable match-music scratch buffer.
    auto install=[&](unsigned address,const music::Data& file) {
        for (unsigned i=0;i<file.size();++i) ram[((address&0x7fffff)+i)^3]=file[i];
    };
    auto args=*ctx;
    if (get<uint32_t>(ram,(music::bank&0x7fffff)+16)!=0x80000000u) {
        install(music::bank,score.pointers);
        args.r4=int32_t(music::bank);
        args.r5=music::waveBase;
        func_80027AD8(ram,&args);
    }
    const unsigned pick=music::choice(themeIdentity^themeSeed);
    const auto song=music::song+pick*music::stride;
    if (get<uint32_t>(ram,song&0x7fffff)!=0x215 || !get<uint32_t>(ram,(song&0x7fffff)+40))
        install(song,score.songs[pick]);
    args.r4=int32_t(music::bank);
    func_80027B14(ram,&args); // one song only, defaults and effects keep their banks
    args.r4=int32_t(song);
    func_80003754(ram,&args);
    const unsigned handle=unsigned(args.r2);
    if (handle) {
        // Reserve headroom for the crowd and ignition sounds. This is
        // the guest's per-song fader, independent of the master volume.
        args.r4=80;
        func_800039BC(ram,&args);
    }
    std::fprintf(stderr,"[megamix] Revenge entrance %u for %04x, handle %u\n",pick+1,themeIdentity,handle);
    return 1;
}
