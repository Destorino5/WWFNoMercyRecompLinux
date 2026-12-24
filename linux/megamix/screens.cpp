// Presentation-thread UI. No game RAM, filesystem calls or scanning on the render hot path.
#include "screens.h"
#include "library.h"
#include "link_import.h"
#include "media.h"
#include "native60_timing.h"
#include "SDL.h"
#if !defined(__APPLE__)
#include "nfd.h"
#endif
#include "recompui/recompui.h"
#include "librecomp/game.hpp"
#include <chrono>
#include <cstdio>
#include <future>
#include <set>
#include <sstream>
#include <string>

#if defined(__APPLE__)
std::future<std::string> nm_mac_pick_media(bool folder);
#endif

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
.path {flex:1; min-width:0dp; padding:13dp 12dp; background-color:#17253a; color:#e6efff; white-space:nowrap;
  overflow:hidden; cursor:pointer; border-radius:7dp; font-size:23dp;}
.tube {font-size:21dp; padding:12dp 10dp; margin-right:9dp; color:#f5bd4b; background-color:#202e47; border-radius:7dp; cursor:pointer;}
.tube:hover {background-color:#355882; color:#ffffff;}
.clear {width:44dp; text-align:center; color:#91a5c4; padding:12dp 0dp; margin-right:8dp; cursor:pointer;}
.empty {color:#a1b3cc;}
.new {color:#73e1b7;}
.warn {color:#ffb475;}
.rows {height:669dp;}
.footer {display:flex; align-items:center; height:66dp;}
.status {flex:1; min-width:0dp; color:#b7c9e3; font-size:23dp; white-space:nowrap; overflow:hidden; }
.detail {font-size:21dp; color:#98b1d1; overflow:hidden; height:55dp; word-break:break-all;}
)css";

struct Manager final : Rml::EventListener {
    Doc* doc{};
    fs::path dir;
    Settings config;
    Map original, edits;
    // Missing-file badges are a snapshot. A scroll, filter, click or hover
    // must never stat the user's file (possibly on a disconnected volume).
    std::set<fs::path> missingFiles;
    std::future<std::set<fs::path>> validation;
    bool recheck=false;
    void validate() {
        if (validation.valid()) { recheck=true; return; }
        recheck=false;
        try {
            validation=std::async(std::launch::async,[files=edits] {
                std::set<fs::path> checked, missing;
                for (const auto& [key,pair]:files) for (const auto& file:pair)
                    if (!file.empty() && checked.insert(file).second && !playable(file))
                        missing.insert(file);
                return missing;
            });
        } catch (...) { message="Could not check for missing files."; }
    }
    void checkFiles() {
        if (!validation.valid() || validation.wait_for(0s)!=std::future_status::ready) return;
        try {
            auto missing=validation.get();
            if (!recheck && missing!=missingFiles) { missingFiles=std::move(missing); dirty=true; }
        } catch (...) { message="Could not check for missing files."; dirty=true; }
        if (recheck) validate();
    }
    string hover, lastDetail;
    bool detailChanged=false;
    Clock::time_point nextScroll{};
#if defined(__APPLE__)
    std::future<string> picker;
    string pickCommand;
#endif
    Scan result;
    std::future<Scan> pending;
    std::stop_source cancel, stopImport;
    std::future<links::Result> incoming;
    std::string destination, title, selectedID;
    Track importing=Video;
    string shared(const string& key,unsigned track) const {
        const auto& path=edits.at(key)[track];
        string names;
        if (path.empty()) return names;
        for (const auto& other:catalogue::entries) {
            const auto id=other.key();
            if (id==key || edits.at(id)[track]!=path) continue;
            if (!names.empty()) names+=", ";
            names+=other.label();
        }
        return names;
    }
    string assignment(const string& key,unsigned track,string confirmation) const {
        const auto names=shared(key,track);
        return names.empty()?confirmation:"Shared with "+names+". Save to keep this assignment.";
    }
    void checkImport() {
        if (!incoming.valid() || incoming.wait_for(0s)!=std::future_status::ready) return;
        dirty=true;
        if (stopImport.stop_requested()) { incoming={}; return; }
        try {
            auto result=incoming.get();
            if (!result.file.empty()) {
                edits.at(destination)[importing]=result.file;
                changed=true;
                message=assignment(destination,importing,
                    std::string(importing==Video?"Assigned video to ":"Assigned music to ")+title+". Save to apply.");
            } else message=result.error;
        } catch (...) { message="Could not store the download. Check free space and permissions."; }
    }
    std::future<SaveResult> saving;
    std::stop_source stopSave;
    void checkSave() {
        if (saving.wait_for(0s)!=std::future_status::ready) return;
        dirty=true;
        try {
            auto result=saving.get();
            if (!result) {
                if (stopSave.stop_requested()) message="Save cancelled. Your edits are still here.";
                else if (!result.failedFile.empty()) message="Nothing saved. Check space and access for "+result.failedFile.string();
                else message="Nothing saved. Check your profile folder and free space.";
                return;
            }
            media::init(dir/"media");
            if (!result.unavailable) { finish(); return; }
            config=Settings::load(dir);
            original=edits=effective(dir/"media",config);
            message="Saved. "+to_string(result.unavailable)+" unavailable files kept their old paths. Check Missing.";
            changed=discarding=review=false;
            validate();
            assigned=true;
            query.clear();
            page=0;
        } catch (...) { message="Could not finish saving. Check your profile and free space."; }
    }
    bool discarding=false;
    void request(string cmd) {
        // Wheel events and pointer-up can arrive in the same poll as Back.
        if (action!="close" && action!="discard") action=std::move(cmd);
    }
    std::vector<size_t> order;
    string action, query, message;
    bool dirty=false, changed=false, review=false, assigned=false;
    size_t page=0, reviewIndex=0;
    static constexpr unsigned rows=8;
    void ProcessEvent(Rml::Event& event) override {
        auto* el=event.GetTargetElement();
        while (el && el!=doc) {
            if (event.GetId()==Rml::EventId::Mouseover && el->HasAttribute("data-path")) {
                // Defer layout until the pointer event has finished bubbling.
                hover=el->GetAttribute<string>("data-path","");
                detailChanged=true;
                break;
            }
            if (event.GetId()==Rml::EventId::Click && el->HasAttribute("data-do")) {
                request(el->GetAttribute<string>("data-do",""));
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
        discarding=assigned=review=changed=false;
        dirty=true;
#if defined(__APPLE__)
        std::fprintf(stderr,"[entrances] opened, %zu saved assignments\n",config.paths.size());
#endif
        nextScroll={};
        missingFiles.clear();
        validate();
        doc=make(context,style,true);
        if (doc) {
            doc->AddEventListener(Rml::EventId::Click,this);
            doc->AddEventListener(Rml::EventId::Mouseover,this);
        }
    }
    void finish() {
#if defined(__APPLE__)
        picker={};
        pickCommand.clear();
#endif
        stopSave.request_stop();
        cancel.request_stop();
        stopImport.request_stop();
        selectedID.clear();
        if (!doc) return;
        doc->RemoveEventListener(Rml::EventId::Click,this);
        doc->RemoveEventListener(Rml::EventId::Mouseover,this);
        close(doc);
    }
#if !defined(__APPLE__)
    fs::path browse(bool folder) {
        nfdnchar_t* file=nullptr;
        const auto status=folder ? NFD_PickFolderN(&file, nullptr) : NFD_OpenDialogN(&file, nullptr, 0, nullptr);
        if (status!=NFD_OKAY) {
            if (status==NFD_ERROR) message="File picker unavailable.";
            return {};
        }
        fs::path selected(file);
        NFD_FreePathN(file);
        return selected;
    }
#endif
    void applyScan() {
        if(!pending.valid() || pending.wait_for(0s)!=std::future_status::ready) return;
        dirty=true;
        // A cancelled job may finish after the library has reopened.
        // Drain it without merging any assignments from the old visit.
        if (cancel.stop_requested()) { pending={}; return; }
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
        if (applied) validate();
        message=to_string(applied)+" matched   /   "+to_string(result.skipped)+" kept   /   "+
            to_string(result.review.size())+" to review"+(result.error?"   /   Some folders unreadable":"");
        page=reviewIndex=0;
        query.clear();
        assigned=applied>0;
        review=false;
    }
    void process() {
        applyScan();
        checkImport();
        if (saving.valid()) {
            if (action=="close") {
                stopSave.request_stop();
                message="Cancelling...";
                dirty=true;
            }
            action.clear();
            checkSave();
            return;
        }
        checkFiles();
#if defined(__APPLE__)
        fs::path picked;
        if (picker.valid()) {
            action.clear();
            if (picker.wait_for(0s)!=std::future_status::ready) return;
            try { picked=picker.get(); }
            catch (...) { message="Could not read the selection. Check the file and its permissions."; dirty=true; return; }
            if (picked.empty()) return;
            action=std::exchange(pickCommand,{});
        }
#endif
        if (action.empty()) return;
        string cmd=std::exchange(action,{});
#if defined(__APPLE__)
        std::fprintf(stderr,"[entrances] %s page=%zu\n",cmd.c_str(),page+1);
#endif
        dirty=true;
        if (cmd=="stop" || (cmd=="close" && !selectedID.empty())) {
            selectedID.clear();
            stopImport.request_stop();
            message="Import cancelled. Existing assignments kept.";
            return;
        }
        if (cmd=="close" || cmd=="discard" || cmd=="save") {
            if (cmd=="close" && changed && !discarding) {
                discarding=true;
                message="Discard unsaved changes? Press Back again to discard or Save to keep them.";
                return;
            }
            if (cmd=="save") {
                if (!selectedID.empty() || (incoming.valid() && !stopImport.stop_requested())) {
                    message="Finish the import or cancel it first."; return;
                }
                if (pending.valid() && !cancel.stop_requested()) {message="Finishing folder scan...";return;}
                if (!config.writable) {message="Cannot read entrances.json. Existing file protected."; return;}
                Settings next=config;
                for (auto& [key,pair]:edits) if (pair!=original.at(key)) next.paths[key]=pair;
                stopSave=std::stop_source{};
                try {
                    saving=std::async(std::launch::async,&Settings::save,std::move(next),dir,stopSave.get_token());
                    message=config.copyMedia ? "Copying assigned files into your profile..." : "Saving assignments...";
                } catch (...) { message="Could not start saving. Your edits are still here."; }
                return;
            }
            finish(); return;
        }
        if (discarding) {discarding=false; message="Editing assignments.";}
#if !defined(__APPLE__)
        if (cmd.starts_with("yt")) {
            if (pending.valid() || incoming.valid()) { message="Wait for the current task to finish.";return; }
            const auto i=std::stoul(cmd.substr(2));
            if (i>=std::size(catalogue::entries)) return;
            auto& target=catalogue::entries[i];
            char* pasted=SDL_GetClipboardText();
            selectedID=links::videoId(pasted?pasted:"");
            SDL_free(pasted);
            if (selectedID.empty()) { message="Copy a YouTube video link, then click YouTube beside the wrestler."; return; }
            destination=target.key();
            title=target.label();
            message="Import "+selectedID+" for "+title+"?";
            return;
        }
        if ((cmd=="fetch" || cmd=="song") && !selectedID.empty() && !incoming.valid()) {
            importing=cmd=="song"?Music:Video;
            stopImport=std::stop_source{};
            try {
                const auto helper=fs::read_symlink("/proc/self/exe").parent_path()/"media_import.py";
                incoming=std::async(std::launch::async,links::fetch,helper,dir/"downloads",selectedID,importing==Music,stopImport.get_token());
                message="Downloading video for "+title+"...";
            } catch (...) { message="Unable to launch the importer."; }
            selectedID.clear();
            return;
        }
#endif
        if (!selectedID.empty()) return;
        if (cmd=="scan" && incoming.valid()) { message="Finish the download before scanning.";return; }
        if (cmd=="copy") {
            config.copyMedia=!config.copyMedia;
            changed=true;
            message=config.copyMedia ? "Save copies existing and future files into your profile. Originals stay in place."
                                     : "New files will use their original paths. Existing copies stay in your profile.";
        }
        if (cmd=="stats") {config.diagnostics=!config.diagnostics;changed=true;}
        if (cmd=="next" && (page+1)*rows<order.size()) ++page;
        if (cmd=="prev" && page) --page;
        if (cmd=="filter") {assigned=!assigned;page=0;}
        if (cmd=="reset") {query.clear(); page=0; assigned=false;}
#if defined(__APPLE__)
        const bool selectFolder=cmd=="scan" && !pending.valid();
        if (picked.empty() && (selectFolder || (cmd.starts_with("set") && !review))) {
            try {
                pickCommand=cmd;
                picker=nm_mac_pick_media(selectFolder);
            } catch (...) { message="File picker unavailable."; }
            return;
        }
        auto browse=[&](bool) { return picked; };
#endif
        if (cmd=="scan" && !pending.valid()) {
            if (auto folder=browse(true);!folder.empty()) {
                message="Scanning "+folder.filename().string()+"...";
                cancel=std::stop_source{};
                try { pending=std::async(std::launch::async,scan,folder,edits,cancel.get_token()); }
                catch (...) { message="Cannot start scan. Existing assignments kept."; }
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
            if (incoming.valid() && key==destination && track==importing) {
                message="Cancel this download before changing this slot.";return;
            }
            auto& path=edits[key][track];
            if (cmd.starts_with("del")) {
                path.clear();
                message="Assignment cleared. The original file stays on disk.";
            } else {
                fs::path selected=review ? result.review.at(reviewIndex) : browse(false);
                if (selected.empty()) return;
                // The Mac panel validates the file off the UI thread.
                // The directory scanner already checked review candidates.
#if !defined(__APPLE__)
                if (!review && !playable(selected)) {
                    message="Select a readable, non-empty file.";
                    return;
                }
#endif
                if (type(selected)!=track) {
                    message=track==Video?"Choose a supported local video.":"Choose a supported local audio file.";
                    return;
                }
                path=selected;
                validate();
                if (review) {
                    result.review.erase(result.review.begin()+reviewIndex);
                    if (reviewIndex>=result.review.size()) reviewIndex=0;
                    review=!result.review.empty();
                }
                message=assignment(key,track,"Assigned "+path.filename().string()+". Save to apply.");
            }
            changed=true;
        }
    }
    void render() {
        if (!doc) return;
        if (!dirty && detailChanged && hover!=lastDetail) {
            if (auto* field=doc->GetElementById("detail")) field->SetInnerRML(esc(hover));
            lastDetail=hover;
        }
        detailChanged=false;
        if (!dirty) return;
        dirty=false;
        lastDetail.clear();
        if (saving.valid()) {
            doc->SetInnerRML("<div class='box'><div class='toolbar'><div class='heading'>Entrances</div>"
                "<div class='action' data-do='close'>Cancel</div></div><div>"+esc(message)+"</div>"
                "<div class='small'>Original files stay in place. You can cancel with Back or Escape.</div></div>");
            return;
        }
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
        button("copy",config.copyMedia?"Copy to profile on":"Copy to profile off",config.copyMedia);
        button("stats",config.diagnostics?"FPS on":"FPS off");
        button("scan",pending.valid()?"Scanning...":"Scan folder");
        button(discarding?"discard":"close",discarding?"Discard":"Back");
        button("save","Save &amp; close",true);
#if defined(__APPLE__)
        html<<"</div><div class='small'>Choose a local video or music file. Playback uses FFmpeg. A music file overrides video audio.</div>"
#else
        html<<"</div><div class='small'>Choose a video or copy its link and click YouTube. A separate music file overrides video audio.</div>"
#endif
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
                <<(e.wcw?"(WCW 1998)":"(WWF 2000)")<<(e.id?"":"  /  Group default")<<"</div></div>";
            auto& pair=edits.at(e.key());
            for (unsigned k=0;k<2;++k) {
                auto& p=pair[k];
                string field=to_string(k)+to_string(i);
                const bool missing=!p.empty() && missingFiles.contains(p);
                const bool edited=p!=original.at(e.key())[k];
                string fallback = !k ? "Choose video" : (pair[0].empty()?"Choose music":"Use video audio");
                if (const auto* g=catalogue::group(e)) {
                    const auto& inherited=edits.at(g->key());
                    if (!inherited[k].empty() || (k==1 && !inherited[0].empty()))
                        fallback=string("Using ")+g->name+(k==1?" theme":" video");
                }
                const string names=shared(e.key(),k);
                const string detail=names.empty()?p.string():"Shared with "+names+" · "+p.string();
                string label=p.empty()?fallback:(missing?"Missing · ":names.empty()?"":"Shared · ")+p.filename().string();
                html<<"<div class='asset'>";
#if !defined(__APPLE__)
                if (!k && !review)
                    html<<"<div class='tube' data-do='yt"<<i<<"' data-path='Use a YouTube link from the clipboard'>YouTube</div>";
#endif
                html<<"<div data-do='set"<<field<<"' class='path "
                    <<(missing?"warn":edited?"new":p.empty()?"empty":"")<<"' data-path=\""<<esc(detail)<<"\">"
                    <<esc(label)<<"</div><div class='clear' data-do='del"<<field<<"'>"<<(p.empty()?"":"×")<<"</div></div>";
            }
            html<<"</div>";
        }
        html<<"</div><div class='footer'><div class='status'>";
        if (incoming.valid() || !selectedID.empty()) {
            html<<esc(message)<<"</div>";
            button("stop","Cancel");
            if (!selectedID.empty()) {
                button("song","Music only");
                button("fetch","Import video",true);
            }
            html<<"</div><div class='detail'>Only import videos you have permission to download. Requires yt-dlp, FFmpeg and Python 3.</div></div>";
            doc->SetInnerRML(html.str());
#if defined(__APPLE__)
        std::fprintf(stderr,"[entrances] updated page=%zu of %zu\n",page+1,count);
#endif
            return;
        }
        if (review && !discarding) html<<"Click the matching "<<(type(result.review[reviewIndex])==Video?"video":"music")<<" slot for "
                        <<esc(result.review[reviewIndex].filename().string());
        else html<<esc(message);
        html<<"</div>"<<page+1<<" / "<<count;
        button("prev","Previous");
        button("next","Next");
        html<<"</div><div id='detail' class='detail'>"
            <<(review?esc(result.review[reviewIndex].string()):"Hover over a file for its full path. Use the mouse wheel or Page Up and Page Down to browse.")
            <<"</div></div>";
        doc->SetInnerRML(html.str());
#if defined(__APPLE__)
        std::fprintf(stderr,"[entrances] updated page=%zu of %zu\n",page+1,count);
#endif
    }
} manager;

Doc *hud=nullptr;
unsigned lastBits=~0u;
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

bool libraryOpen() { return manager.doc!=nullptr; }

bool handle(const SDL_Event& event) {
    if (!manager.doc && event.type==SDL_KEYDOWN && event.key.keysym.sym==SDLK_F9 && !event.key.repeat) {
        diagnostics=!diagnostics; return true;
    }
    if (!manager.doc) return false;
#if defined(__APPLE__)
    // AppKit owns input while its sheet is open. Do not let a click land
    // on the row behind it, even if a pending scan has changed the list.
    if (manager.picker.valid() && ((event.type>=SDL_KEYDOWN && event.type<=SDL_TEXTINPUT) ||
        (event.type>=SDL_MOUSEMOTION && event.type<=SDL_MOUSEWHEEL) ||
        (event.type>=SDL_CONTROLLERAXISMOTION && event.type<=SDL_CONTROLLERBUTTONUP))) return true;
#endif
    if (manager.saving.valid()) {
        if ((event.type==SDL_KEYDOWN && event.key.keysym.sym==SDLK_ESCAPE) ||
            (event.type==SDL_CONTROLLERBUTTONDOWN && event.cbutton.button==SDL_CONTROLLER_BUTTON_B))
            manager.request("close");
        return event.type==SDL_KEYDOWN || event.type==SDL_KEYUP || event.type==SDL_MOUSEWHEEL ||
               event.type==SDL_CONTROLLERAXISMOTION || event.type==SDL_CONTROLLERBUTTONDOWN ||
               event.type==SDL_CONTROLLERBUTTONUP;
    }
    if (event.type==SDL_CONTROLLERAXISMOTION || event.type==SDL_KEYUP) return true;
    if (event.type==SDL_MOUSEWHEEL) {
        // A trackpad can send dozens of momentum events in a single flick.
        // Horizontal motion and zero deltas must not advance a page.
        const auto now=Clock::now();
        if (event.wheel.y && now>=manager.nextScroll && manager.action.empty()) {
            manager.request(event.wheel.y>0?"prev":"next");
            manager.nextScroll=now+125ms;
        }
        return true;
    }
    if (event.type==SDL_CONTROLLERBUTTONDOWN || event.type==SDL_CONTROLLERBUTTONUP) {
        if (event.cbutton.button==SDL_CONTROLLER_BUTTON_B && event.type==SDL_CONTROLLERBUTTONDOWN)
            manager.request("close");
        return true;
    }
    if (event.type==SDL_KEYDOWN) {
        auto key=event.key.keysym.sym;
        if(key==SDLK_ESCAPE) { if (!event.key.repeat) manager.request("close"); }
        else if(key==SDLK_PAGEDOWN) manager.request("next");
        else if(key==SDLK_PAGEUP) manager.request("prev");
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
    else { manager.applyScan(); manager.checkImport(); }
    if (!inGame || paused || !diagnostics) {
        close(hud);lastBits=~0u;return false;
    }
    pollStats();
    if (lastBits==1 && hud) return true;
    lastBits=1;
    if (!hud) hud=make(context,R"css(
        .bar {position:absolute; left:0; top:0; width:100%; text-align:center; background-color:#080e1bf4;
              padding:10dp 0dp; font-size:24dp; color:#f5c461;}
    )css");
    if (!hud) return false;
    hud->SetInnerRML("<div class='bar'>"+perf+"</div>");
    return true;
}
void dispose() { manager.finish();close(hud); }
}
