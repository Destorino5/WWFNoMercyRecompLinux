// No copyrighted files or media decoders needed. Run via media_test.sh.
#include "library.h"
#include "exhibition.h"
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
        auto w=catalogue::lookup(0x305,i);
        assert(w && w->key()==(i%2 ? "wwf-2000/the-goodfather" : "wwf-2000/godfather"));
    }
    auto add=[&](const char* filename){
        auto path=scanRoot/filename;
        fs::create_directories(path.parent_path());
        std::ofstream(path)<<"local";
        return path;
    };
    auto v=add("WM/KANE 2000 [HD].Mp4");
    auto m=add("songs/Kane Theme.FLAC");
    auto wcw=add("Jericho 1998.webm");
    auto wwf=add("Chris Jericho - 2000.MKV");
    auto typo=add("The Rcok entrance.mov");
    auto page=add("wcw - D.D.P. (98).mp3");
    add("Jericho.mp4");
    add("Kane and the Rock.mp4");
    add("Taz.mp4");
    add("Tazz.mp4");
    add("Undertaker WCW 1998.webm");
    add("Kane.txt");
    add("stock.avi");
    auto result=scan(scanRoot,{});
    assert(!result.error && result.found==6 && result.review.size()==6);
    assert(result.suggestions.at("wwf-2000/kane")==Pair({v,m}));
    assert(result.suggestions.at("wwf-2000/rock")[Video]==typo);
    assert(result.suggestions.at("wwf-2000/chris-jericho")[Video]==wwf);
    assert(result.suggestions.at("wcw-1998/jericho")[Video]==wcw);
    assert(result.suggestions.at("wcw-1998/ddp")[Music]==page);
    auto repeat=scan(scanRoot,result.suggestions);
    assert(repeat.found==0 && repeat.skipped==6);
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
    std::ofstream(dir/"entrances.json")<<"{invalid";
    assert(!Settings::load(dir).save(dir) && fs::file_size(dir/"entrances.json")==8);

    // A held page key must not alternate pages. Back consumes B and leaves
    // the game's selection alone. Ignore inputs belonging to the other pad.
    using namespace exhibition;
    auto input=[](unsigned pad,uint16_t bits){filter(pad,bits);return bits;};
    constexpr unsigned arenas=(1u<<16)|4;
    context=arenas;
    assert(input(1,0x800)==0x800 && !toggle);
    assert(input(0,0x30)==0x30 && !toggle); // L and R remain native
    assert(input(0,0x800)==0 && toggle.exchange(0)==arenas);
    context=arenas|2;
    assert(input(0,0x800)==0 && !toggle);
    assert(input(0,0x8000)==0x8000 && !toggle);
    assert(input(0,0x4000)==0 && toggle.exchange(0)==(arenas|2));
    context=0;
    assert(input(0,0xffff)==0xffff);
    std::cout<<keys.size()<<" independent mappings, manual edits and guest navigation passed.\n";
}
