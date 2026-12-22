// No copyrighted files or media decoders needed. Run via media_test.sh.
#include "library.h"
#include <cassert>
#include <fstream>
#include <set>
#include <iostream>

using namespace megamix;
using namespace megamix::library;
int main(int argc, char** argv) {
    assert(argc==2);
    const fs::path dir=fs::absolute(argv[1]), scanRoot=dir/"local library";
    std::set<std::string> keys, slugs;
    std::set<unsigned> stock;
    for (auto& w : catalogue::entries) {
        assert(keys.insert(w.key()).second && slugs.insert(w.slug).second);
        if (!w.wcw) stock.insert(w.id);
        for (unsigned i=0;i<4;++i) if (w.attire & (1u<<i))
            assert(catalogue::lookup(w.id,i)==&w);
    }
    assert(stock.size()==64 && !catalogue::lookup(0,0));
    assert(catalogue::lookup(0x609,3)->label()=="Funaki (WWF 2000)");
    // Two gimmicks on one in-game roster slot. Alternating the attire
    // changes the entrance without replacing the other media assignment.
    for (unsigned i=0;i<4;i++) {
        auto chris=catalogue::lookup(unsigned(Wrestler::Kanyon),i);
        assert(chris && chris->key()==(i%2 ? "wcw-1998/mortis" : "wcw-1998/kanyon"));
        auto w=catalogue::lookup(0x305,i);
        assert(w && w->key()==(i%2 ? "wwf-2000/the-goodfather" : "wwf-2000/godfather"));
    }
    auto add=[&](const char* filename){
        auto path=scanRoot/filename;
        fs::create_directories(path.parent_path());
        std::ofstream(path)<<"local";
        return path;
    };
    {
        auto& white=*catalogue::lookup(unsigned(Wrestler::Hogan),0);
        auto& red=*catalogue::lookup(unsigned(Wrestler::Sting),3);
        auto& raven=*catalogue::lookup(unsigned(Wrestler::Raven),1);
        auto a=add("nWo White.mp3"),b=add("nWo Red.mp4"),c=add("Sting.mp4");
        auto scanResult=scan(scanRoot,{});
        assert(scanResult.suggestions.at("wcw-1998/nwo-white")[Music]==a);
        assert(scanResult.suggestions.at("wcw-1998/nwo-red")[Video]==b);
        auto paths=scanResult.suggestions;
        assert(playbackFiles(paths,white)[Music]==a);
        assert(playbackFiles(paths,red)==Pair({c,b}));
        assert(playbackFiles(paths,raven)==Pair{});
        paths[red.key()][Music]=a;
        assert(playbackFiles(paths,red)==Pair({c,a}));
        paths[red.key()][Music].clear();
        assert(playbackFiles(paths,red)==Pair({c,b}));
        fs::remove(b);
        assert(playbackFiles(paths,red)==Pair({c,c}));
        fs::remove(a); fs::remove(c);
    }
    for (auto slug:{"yuji-nagata","larry-zbyszko","barbarian","wrath","la-parka","stevie-ray",
                    "eddy-guerrero","psychosis","rey-mysterio","dean-malenko-98","juventud-guerrera","ultimo-dragon","chavo-guerrero","alex-wright"}) {
        const auto path=add((std::string("WCW 1998/")+slug+".mp4").c_str());
        const auto batch=scan(scanRoot,{});
        assert(batch.suggestions.at(std::string("wcw-1998/")+slug)[Video]==path);
        fs::remove(path);
    }
    {
        const auto a=add("WWF 2000/Dean Malenko.mp4"), b=add("WCW 1998/Dean Malenko.mp4");
        const auto c=add("WCW 1998/Chavo Guerrero.mp4"), d=add("WCW 1998/Eddie Guerrero.mp4");
        const auto loose=add("Dean Malenko.mp4");
        const auto batch=scan(scanRoot,{});
        assert(batch.suggestions.at("wwf-2000/dean-malenko")[Video]==a);
        assert(batch.suggestions.at("wcw-1998/dean-malenko-98")[Video]==b);
        assert(batch.suggestions.at("wcw-1998/chavo-guerrero")[Video]==c);
        assert(batch.suggestions.at("wcw-1998/eddy-guerrero")[Video]==d);
        assert(batch.review.size()==1 && batch.review.front()==loose);
        for (auto& path : {a,b,c,d,loose}) fs::remove(path);
    }
    auto v=add("WM/KANE 2000 [HD].Mp4");
    auto m=add("songs/Kane Theme.FLAC");
    auto wcw=add("Jericho 1998.webm");
    auto wwf=add("Chris Jericho - 2000.MKV");
    auto wcwBenoit=add("Chris Benoit WCW 1998.mp4");
    auto wwfBenoit=add("Benoit WWF 2000.mp4");
    auto typo=add("The Rcok entrance.mov");
    auto page=add("wcw - D.D.P. (98).mp3");
    add("Jericho.mp4");
    add("Kane and the Rock.mp4");
    add("Taz.mp4");
    add("Tazz.mp4");
    add("Undertaker WCW 1998.webm");
    add("Kane.txt");
    add("stock.avi");
    std::stop_source cancel;
    cancel.request_stop();
    auto abandoned=scan(scanRoot,{},cancel.get_token());
    assert(!abandoned.found && abandoned.suggestions.empty() && abandoned.review.empty());
    auto result=scan(scanRoot,{});
    assert(!result.error && result.found==8 && result.review.size()==6);
    assert(result.suggestions.at("wwf-2000/kane")==Pair({v,m}));
    assert(result.suggestions.at("wwf-2000/rock")[Video]==typo);
    assert(result.suggestions.at("wwf-2000/chris-jericho")[Video]==wwf);
    assert(result.suggestions.at("wcw-1998/jericho")[Video]==wcw);
    assert(result.suggestions.at("wcw-1998/ddp")[Music]==page);
    assert(result.suggestions.at("wcw-1998/benoit")[Video]==wcwBenoit);
    assert(result.suggestions.at("wwf-2000/chris-benoit")[Video]==wwfBenoit);
    auto repeat=scan(scanRoot,result.suggestions);
    assert(repeat.found==0 && repeat.skipped==8);
    assert(scan(dir/"not present",{}).error);
    auto settings=Settings::load(dir);
    assert(settings.writable && settings.paths.empty());
    settings.paths=result.suggestions;
    settings.diagnostics=true;
    assert(settings.save(dir));
    auto loaded=Settings::load(dir);
    assert(loaded.writable && loaded.paths==settings.paths && loaded.diagnostics);
    auto old=dir/"media";
    fs::create_directories(old);
    fs::copy_file(v,old/"kane.mp4");
    loaded.paths["wwf-2000/kane"]={};
    assert(loaded.save(dir));
    assert(effective(old,Settings::load(dir)).at("wwf-2000/kane")[Video].empty());
    assert(fs::exists(v) && fs::exists(old/"kane.mp4"));
    // Opting in after a previous save migrates all assigned files on the
    // next Save. Keep shared sources shared and distinct basenames distinct.
    const auto profile=dir/"profile";
    const auto one=add("one/theme.mp4"), two=add("two/theme.mp4");
    std::ofstream(two)<<"second clip";
    const auto bad=dir/"missing.mp3";
    Settings prior;
    prior.paths["wcw-1998/kanyon"]={one,m};
    prior.paths["wcw-1998/mortis"]={two,bad};
    prior.paths["wcw-1998/saturn"]={one,{}};
    prior.paths["wwf-2000/kane"]={};
    auto local=profile/"downloads"/"local.webm";
    fs::create_directories(local.parent_path());
    fs::copy_file(v,local);
    prior.paths["wwf-2000/tazz"]={local,{}};
    assert(prior.save(profile));
    auto migrate=Settings::load(profile);
    assert(!migrate.copyMedia && migrate.paths==prior.paths);
    migrate.copyMedia=true;
    assert(!migrate.save(profile,cancel.get_token()));
    assert(Settings::load(profile).paths==prior.paths && !fs::exists(profile/"media"));
    auto saved=migrate.save(profile);
    assert(saved && saved.unavailable==1);
    auto managed=Settings::load(profile);
    const auto a=managed.paths.at("wcw-1998/kanyon"), b=managed.paths.at("wcw-1998/mortis");
    assert(managed.copyMedia && b[1]==bad && a[0]!=b[0] && a[0].filename()==one.filename());
    assert(a[0]==managed.paths.at("wcw-1998/saturn")[0]);
    assert(managed.paths.at("wwf-2000/tazz")[0]==local && managed.paths.at("wwf-2000/kane")==Pair{});
    for (auto f:{a[0],a[1],b[0]}) assert(f.parent_path().parent_path()==profile/"media"/"library");
    assert(fs::file_size(a[0])==fs::file_size(one) && fs::file_size(b[0])==fs::file_size(two));
    assert(fs::exists(m) && fs::exists(one) && fs::exists(two));
    fs::remove(one);
    assert(playable(a[0]) && managed.save(profile));
    assert(Settings::load(profile).paths==managed.paths);
    managed.paths["wcw-1998/mortis"][1]=page;
    assert(managed.save(profile));
    managed=Settings::load(profile);
    auto newMusic=managed.paths.at("wcw-1998/mortis")[1];
    assert(newMusic!=page && playable(newMusic));
    managed.copyMedia=false;
    assert(managed.save(profile) && Settings::load(profile).paths==managed.paths && fs::exists(newMusic));

    // Force a failure publishing the config after file creation. The private
    // staging directory must be rolled back and the source must survive.
    const auto blocked=dir/"blocked";
    fs::create_directories(blocked/"entrances.json");
    assert(!migrate.save(blocked) && fs::is_empty(blocked/"media"/"library") && fs::exists(two));
    std::ofstream(dir/"entrances.json")<<"{invalid";
    assert(!Settings::load(dir).save(dir) && fs::file_size(dir/"entrances.json")==8);

    std::cout<<keys.size()<<" independent mappings and manual edits passed.\n";
}
