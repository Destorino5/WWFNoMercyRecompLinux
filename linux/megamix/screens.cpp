// Presentation-thread UI. No game RAM, filesystem calls or scanning on the render hot path.
#include "screens.h"
#include "library.h"
#include "media.h"
#include "native60_timing.h"
#include "SDL.h"
#include "nfd.h"
#include "recompui/recompui.h"
#include "librecomp/game.hpp"
#include <chrono>
#include <cstdio>
#include <future>
#include <sstream>

namespace megamix::screens {
namespace {
using namespace display;
using namespace library;
using namespace std::chrono_literals;
using std::string;
using std::to_string;
using Clock = std::chrono::steady_clock;
using Doc = Rml::ElementDocument;

string esc(std::string_view text) {
    string out;
    for (char c : text) {
        switch (c) {
        case '&': out+="&amp;"; break;
        case '<': out+="&lt;"; break;
        case '>': out+="&gt;"; break;
        case '"': out+="&quot;"; break;
        default: out+=c;
        }
    }
    return out;
}
string lower(string s) {
    for (auto& c:s) c=char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
Doc* make(Rml::Context* context, const string& css, bool interactive=false) {
    auto* d=context->LoadDocumentFromMemory(
        "<rml><head><style>body {position:absolute; top:0; left:0; width:100%; height:100%; "
        "font-family: Inter Variable; font-size:25dp; color:#f3f5ff; "+
        string(interactive ? "" : "pointer-events:none;")+"} "+css+"</style></head><body></body></rml>");
    if (d) d->Show(interactive ? Rml::ModalFlag::Modal : Rml::ModalFlag::None,Rml::FocusFlag::None);
    return d;
}
void close(Doc*& doc) { if(doc) doc->Close(); doc=nullptr; }

constexpr auto style = R"css(
body {background-color:#0b101c;}
.box {position:absolute; left:5%; top:42dp; width:90%;}
.toolbar {display:flex; align-items:center; height:80dp;}
.heading {font-size:48dp; font-weight:bold; flex:1;}
.small {font-size:23dp; color:#a4b5ce;}
.action {display:block; padding:14dp 21dp; margin-left:12dp; background-color:#202e47;
 border-radius:9dp; color:#f0f5ff; cursor:pointer;}
.action:hover, .path:hover, .clear:hover {background-color:#355882; color:#ffffff;}
.primary {background-color:#f5bd4b; color:#111722; font-weight:bold;}
.primary:hover {background-color:#ffda84; color:#111722;}
.filters {display:flex; align-items:center; height:82dp;}
.query {flex:1; padding:13dp 17dp; color:#e1eaf7; background-color:#152238; border-radius:8dp;}
.header, .row {display:flex; align-items:center; height:82dp; border-bottom:1dp #2b3a52;}
.header {height:44dp; color:#95aac9; font-size:21dp; font-weight:bold;}
.name {line-height:30dp; width:28%; padding-left:12dp; font-size:25dp;}
.asset {width:36%; display:flex; align-items:center;}
.path {flex:1; padding:13dp 12dp; background-color:#17253a; color:#e6efff; white-space:nowrap;
  overflow:hidden; cursor:pointer; border-radius:7dp; font-size:23dp;}
.clear {width:44dp; text-align:center; color:#91a5c4; padding:12dp 0dp; margin-right:8dp; cursor:pointer;}
.empty {color:#a1b3cc;}
.new {color:#73e1b7;}
.warn {color:#ffb475;}
.rows {height:669dp;}
.footer {display:flex; align-items:center; height:66dp;}
.status {flex:1; color:#b7c9e3; font-size:23dp; white-space:nowrap; overflow:hidden; }
.detail {font-size:21dp; color:#98b1d1; overflow:hidden; height:55dp; word-break:break-all;}
)css";

struct Manager final : Rml::EventListener {
    Doc* doc{};
    fs::path dir;
    Settings config;
    Map original, edits;
    Scan result;
    std::future<Scan> pending;
    std::vector<size_t> order;
    string action, query, message;
    bool dirty=false, changed=false, review=false, assigned=false;
    size_t page=0, reviewIndex=0;
    static constexpr unsigned rows=8;
    void ProcessEvent(Rml::Event& event) override {
        auto* el=event.GetTargetElement();
        while (el && el!=doc) {
            if (event.GetId()==Rml::EventId::Mouseover && el->HasAttribute("data-path")) {
                if (auto* field=doc->GetElementById("detail"))
                    field->SetInnerRML(esc(el->GetAttribute<string>("data-path","")));
                break;
            }
            if (event.GetId()==Rml::EventId::Click && el->HasAttribute("data-do")) {
                action=el->GetAttribute<string>("data-do","");
                break;
            }
            el=el->GetParentNode();
        }
    }
    void start(Rml::Context* context) {
        dir=recomp::get_config_path()/"megamix";
        config=Settings::load(dir);
        original=edits=effective(dir/"media",config);
        result={};
        action=query="";
        message=config.writable ? "Select a folder to match local files, or click a video or music slot." :
            "Cannot read entrances.json. Saving disabled to protect your mappings.";
        page=reviewIndex=0;
        assigned=review=changed=false;
        dirty=true;
        doc=make(context,style,true);
        if (doc) {
            doc->AddEventListener(Rml::EventId::Click,this);
            doc->AddEventListener(Rml::EventId::Mouseover,this);
        }
    }
    void finish() {
        if (!doc) return;
        doc->RemoveEventListener(Rml::EventId::Click,this);
        doc->RemoveEventListener(Rml::EventId::Mouseover,this);
        close(doc);
    }
    fs::path browse(bool folder) {
        nfdnchar_t* file=nullptr;
        auto status=folder?NFD_PickFolderN(&file,nullptr):NFD_OpenDialogN(&file,nullptr,0,nullptr);
        if (status!=NFD_OKAY) {
            if (status==NFD_ERROR) message="File picker unavailable. Check the desktop portal.";
            return {};
        }
        fs::path selected(file);
        NFD_FreePathN(file);
        return selected;
    }
    void applyScan() {
        if(!pending.valid() || pending.wait_for(0s)!=std::future_status::ready) return;
        dirty=true;
        try { result=pending.get(); }
        catch (...) { message="Could not read that folder. Existing assignments kept."; return; }
        unsigned applied=0;
        for (auto& [key,files]:result.suggestions) for(unsigned i=0;i<2;++i) {
            if (edits[key][i].empty() && !files[i].empty()) {
                edits[key][i]=files[i];
                ++applied;
            }
        }
        changed|=applied>0;
        message=to_string(applied)+" matched   /   "+to_string(result.skipped)+" kept   /   "+
            to_string(result.review.size())+" to review"+(result.error?"   /   Some folders unreadable":"");
        page=reviewIndex=0;
        query.clear();
        assigned=applied>0;
        review=false;
    }
    void process() {
        applyScan();
        if (action.empty()) return;
        string cmd=std::exchange(action,{});
        dirty=true;
        if (cmd=="close" || cmd=="save") {
            if (pending.valid()) {message="Finishing folder scan...";return;}
            if (cmd=="save") {
                for (auto& [key,pair]:edits) if (pair!=original[key]) config.paths[key]=pair;
                if (!config.save(dir)) { message="Could not save entrances.json. Check your profile folder."; return; }
                media::init(dir/"media");
            }
            finish(); return;
        }
        if (cmd=="stats") {config.diagnostics=!config.diagnostics;changed=true;}
        if (cmd=="next") ++page;
        if (cmd=="prev" && page) --page;
        if (cmd=="filter") {assigned=!assigned;page=0;}
        if (cmd=="reset") {query.clear(); page=0; assigned=false;}
        if (cmd=="scan" && !pending.valid()) {
            if (auto folder=browse(true);!folder.empty()) {
                message="Scanning "+folder.filename().string()+"...";
                pending=std::async(std::launch::async,scan,folder,edits);
            }
        }
        if (cmd=="review" && !result.review.empty()) {
            review=!review;
            assigned=false;
            page=0;
        }
        if (cmd=="skip" && !result.review.empty()) reviewIndex=(reviewIndex+1)%result.review.size();
        if (cmd.starts_with("set") || cmd.starts_with("del")) {
            unsigned i=std::stoul(cmd.substr(4)), track=unsigned(cmd[3]-'0');
            if (i>=std::size(catalogue::entries) || track>1) return;
            auto key=catalogue::entries[i].key();
            auto& path=edits[key][track];
            if (cmd.starts_with("del")) {
                path.clear();
                message="Assignment cleared. The original file stays on disk.";
            } else {
                fs::path selected=review ? result.review.at(reviewIndex) : browse(false);
                if (selected.empty()) return;
                if (!playable(selected) || type(selected)!=track) {
                    message=track==Video?"Choose a supported local video.":"Choose a supported local audio file.";
                    return;
                }
                path=selected;
                if (review) {
                    result.review.erase(result.review.begin()+reviewIndex);
                    if (reviewIndex>=result.review.size()) reviewIndex=0;
                    review=!result.review.empty();
                }
                message="Assigned "+path.filename().string()+". Save to apply.";
            }
            changed=true;
        }
    }
    void render() {
        if (!doc || !dirty) return;
        dirty=false;
        order.clear();
        for (size_t i=0;i<std::size(catalogue::entries);++i) {
            auto& e=catalogue::entries[i];
            auto& files=edits.at(e.key());
            if (assigned && files[0].empty() && files[1].empty()) continue;
            if (!query.empty() && lower(e.label()+" "+e.slug+" "+e.aliases).find(query)==string::npos) continue;
            order.push_back(i);
        }
        std::sort(order.begin(),order.end(),[](size_t i,size_t j){
            return catalogue::entries[i].label()<catalogue::entries[j].label();
        });
        size_t count=std::max<size_t>(1,(order.size()+rows-1)/rows);
        page=std::min(page,count-1);
        std::ostringstream html;
        auto button=[&](string key,string label,bool primary=false){
            html<<"<div class='action"<<(primary?" primary":"")<<"' data-do='"<<key<<"'>"<<label<<"</div>";
        };
        html<<"<div class='box'><div class='toolbar'><div class='heading'>Entrances</div>";
        button("stats",config.diagnostics?"FPS on":"FPS off");
        button("scan",pending.valid()?"Scanning...":"Scan folder");
        button("close",changed?"Discard":"Back");
        button("save","Save &amp; close",true);
        html<<"</div><div class='small'>Videos use their own audio unless you choose a music file. Nitro plays audio only.</div>"
            <<"<div class='filters'><div class='query'>"<<(query.empty()?"Type to search all wrestlers":esc(query))<<"</div>";
        button("reset","Clear search");
        button("filter",assigned?"Show all":"Assigned only");
        if (!result.review.empty()) button("review",review?"Done reviewing":"Review "+to_string(result.review.size()),review);
        if (review) button("skip","Skip file");
        html<<"</div><div class='header'><div class='name'>WRESTLER / ERA</div><div class='asset'>VIDEO</div>"
              "<div class='asset'>MUSIC OVERRIDE</div></div><div class='rows'>";
        if (order.empty()) html<<"<div class='row'>No matches. Clear the search or change the filter.</div>";
        for(size_t j=page*rows;j<std::min(order.size(),(page+1)*rows);++j) {
            size_t i=order[j];
            auto& e=catalogue::entries[i];
            html<<"<div class='row'><div class='name'>"<<esc(e.name)<<"<div class='small'>"
                <<(e.wcw?"(WCW 1998)":"(WWF 2000)")<<(e.id?"":"  /  Media only")<<"</div></div>";
            auto& pair=edits.at(e.key());
            for (unsigned k=0;k<2;++k) {
                auto& p=pair[k];
                string field=to_string(k)+to_string(i);
                const bool missing=!p.empty() && !playable(p);
                const bool edited=p!=original.at(e.key())[k];
                string fallback = !k ? "Choose video" : (pair[0].empty()?"Choose music":"Use video audio");
                string label=p.empty()?fallback:(missing?"Missing · ":"")+p.filename().string();
                html<<"<div class='asset'><div data-do='set"<<field<<"' class='path "
                    <<(missing?"warn":edited?"new":p.empty()?"empty":"")<<"' data-path=\""<<esc(p.string())<<"\">"
                    <<esc(label)<<"</div><div class='clear' data-do='del"<<field<<"'>"<<(p.empty()?"":"×")<<"</div></div>";
            }
            html<<"</div>";
        }
        html<<"</div><div class='footer'><div class='status'>";
        if (review) html<<"Click the matching "<<(type(result.review[reviewIndex])==Video?"video":"music")<<" slot for "
                        <<esc(result.review[reviewIndex].filename().string());
        else html<<esc(message);
        html<<"</div>"<<page+1<<" / "<<count;
        button("prev","Previous");
        button("next","Next");
        html<<"</div><div id='detail' class='detail'>"
            <<(review?esc(result.review[reviewIndex].string()):"Hover over a file for its full path. Use the mouse wheel or Page Up and Page Down to browse.")
            <<"</div></div>";
        doc->SetInnerRML(html.str());
    }
} manager;

Doc *hud=nullptr;
unsigned lastBits=~0u;
bool queued=false;
string perf;
void pollStats() {
    static auto last=Clock::now();
    static uint64_t t0=ticks,p0=poses,v0=presents,g0=generated;
    auto now=Clock::now();
    double sec=std::chrono::duration<double>(now-last).count();
    if (sec<.5) return;
    auto t=ticks.load(),p=poses.load(),v=presents.load(),g=generated.load();
    double fps=(v-v0)/sec;
    char line[240];
    snprintf(line,sizeof(line),"%.0f FPS  ·  %.1f ms  |  Game %.0f Hz  ·  Poses %.0f/s  |  %s  ·  %s (+%.0f/s)  ·  RT %s",
        fps,fps>0?1000./fps:0.,(t-t0)/sec,(p-p0)/sec,nomercy::smoothRequested?"Smooth 60":"Original 30",
        doubled?"2X":"Off",(g-g0)/sec,rayTracing?"on":"off");
    if (t==t0)
        snprintf(line,sizeof(line),"%.0f FPS  ·  %.1f ms  |  %s  ·  Interpolation %s  ·  RT %s",
            fps,fps>0?1000./fps:0.,nomercy::smoothRequested?"Smooth 60":"Original 30",
            doubled?"2X":"Off",rayTracing?"on":"off");
    perf=line;
    last=now;t0=t;p0=p;v0=v;g0=g;
    lastBits=~0u;
}
}

bool handle(const SDL_Event& event) {
    if (!manager.doc && event.type==SDL_KEYDOWN && event.key.keysym.sym==SDLK_F9 && !event.key.repeat) {
        diagnostics=!diagnostics; return true;
    }
    if (!manager.doc) return false;
    if (event.type==SDL_MOUSEWHEEL) {
        manager.action=event.wheel.y>0?"prev":"next"; return true;
    }
    if (event.type==SDL_CONTROLLERBUTTONDOWN || event.type==SDL_CONTROLLERBUTTONUP) {
        if (event.cbutton.button==SDL_CONTROLLER_BUTTON_B && event.type==SDL_CONTROLLERBUTTONDOWN)
            manager.action="close";
        return true;
    }
    if (event.type==SDL_KEYDOWN) {
        auto key=event.key.keysym.sym;
        if(key==SDLK_ESCAPE) manager.action="close";
        else if(key==SDLK_PAGEDOWN) manager.action="next";
        else if(key==SDLK_PAGEUP) manager.action="prev";
        else if(key==SDLK_BACKSPACE && !manager.query.empty()) manager.query.pop_back();
        else if(key>=32 && key<=126 && manager.query.size()<50) manager.query+=char(key);
        manager.dirty=true;
        if(key!=SDLK_PAGEDOWN && key!=SDLK_PAGEUP) manager.page=0;
        return true;
    }
    return false;
}

bool update(Rml::Context* context, bool inGame, bool paused) {
    if (!inGame && openLibrary.exchange(false) && !manager.doc) manager.start(context);
    if (manager.doc) { manager.process(); manager.render(); }
    auto state=selection.load();
    if (!inGame || paused || (!state.page && !diagnostics)) {
        close(hud);lastBits=~0u;return false;
    }
    if (diagnostics) pollStats();
    const unsigned bits=state.page|(state.slot<<3)|(state.ddp<<4)|(state.nitro<<6)|
        (state.browsing<<7)|(unsigned(diagnostics.load())<<8)|(state.available<<9)|
        (state.first<<10)|(state.second<<18);
    if (bits==lastBits && hud) return true;
    lastBits=bits;
    if (!queued && !portrait.rgba.empty() && !arena.rgba.empty()) {
        recompui::queue_image_from_bytes_rgba32("?/mm/ddp",portrait.rgba,portrait.width,portrait.height);
        recompui::queue_image_from_bytes_rgba32("?/mm/nitro",arena.rgba,arena.width,arena.height);
        queued=true;
    }
    if (!hud) hud=make(context,R"css(
        .bar {position:absolute; left:0; width:100%; text-align:center; background-color:#080e1bf4;
              padding:10dp 0dp; font-size:24dp; color:#f5c461;}
        .panel {position:absolute; left:18%; top:25%; width:64%; background-color:#101728;
                border:2dp #667fa0; border-radius:14dp; text-align:center; padding:30dp 0dp;}
        .title {font-size:48dp; font-weight:bold; color:#ffcb69;}
        .who {font-size:36dp; font-weight:bold; margin:14dp;}
        .photo {display:block; margin:23dp auto; height:252dp; width:252dp;}
        .chosen {position:absolute; left:50%; top:83dp; margin-left:266dp; width:328dp; height:373dp;
                 background-color:#101728; text-align:center; font-size:38dp; font-weight:bold;
                 border:3dp #ad8856; border-radius:12dp; color:#ffd177;}
        .bill {position:absolute; left:50%; top:712dp; margin-left:-720dp; width:1440dp; height:247dp;
               text-align:center; background-color:#0c1221; padding:62dp 0dp 0dp; border-top:4dp #ad8856;
               font-weight:bold; font-size:46dp; line-height:65dp;}
        .event {font-size:30dp; color:#f6c476; line-height:48dp;}
    )css");
    if (!hud) return false;
    string out;
    if (diagnostics) out="<div class='bar' style='top:0;'>"+perf+"</div>";
    string line;
    if (state.page==Arenas || state.page==Superstars) {
        const bool venue=state.page==Arenas;
        if (state.browsing) {
            out+="<div class='panel'><div class='title'>"+string(venue?"WCW 1998":"WCW 1998 1")+"</div>";
            if (queued) out+="<img class='photo' src='?/mm/"+string(venue?"nitro":"ddp")+"' />";
            out+="<div class='who'>"+string(venue?"Monday Nitro":"Diamond Dallas Page")+
                "</div>Confirm to select   ·   Z to return</div>";
        }
        else if (queued && !venue && state.slot && (state.ddp&1)) {
            out+="<div class='chosen'><img class='photo' src='?/mm/ddp' />DDP</div>";
        }
        line=state.browsing || !state.available?"":venue?"Z    WCW Monday Nitro":"Z    WCW 1998 1    /    Diamond Dallas Page";
    }
    if (state.page==Versus && (state.first || state.second)) {
        auto billing=[](unsigned fighter, bool guest, const char* fallback) -> string {
            if (guest) return "DDP";
            return fighter ? esc(catalogue::entries[fighter-1].name) : fallback;
        };
        out+="<div class='bill'><div class='event'>"+string(state.nitro?"WCW MONDAY NITRO   /   ":"")+
             "SINGLE MATCH</div>"+billing(state.first, state.ddp&1, "Player 1")+"   vs   "+
             billing(state.second, state.ddp&2, "Player 2")+"</div>";
    }
    else if (state.page && !state.browsing) {
        if (state.nitro && state.page!=Arenas) line+="    ·    Nitro";
        if (state.ddp & 1) line+="    ·    P1 DDP";
        if (state.ddp & 2) line+="    ·    P2 DDP";
    }
    if (line.starts_with("    ·    ")) line.erase(0,string("    ·    ").size());
    if (!line.empty()) out+="<div class='bar' style='bottom:0;'>"+line+"</div>";
    hud->SetInnerRML(out);
    return true;
}
void dispose() { manager.finish();close(hud); }
}
