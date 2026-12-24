#include "entrance_frame.h"
// Standalone ROM-pair verification. Build separately, without registry.cpp.
#include "megamix/registry.h"
#include "megamix/revenge.h"
#include "megamix/cutter.h"
#include "megamix/pyro.h"
#include "megamix/revenge_files.h"
#include "megamix/revenge_moves.h"
#include "megamix/page_moves.h"
#include "megamix/revenge_music.h"
#include "megamix/stage_movie.h"
#include <bit>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>

extern "C" uint32_t nm_sting_bat(uint8_t*,unsigned,unsigned,unsigned,unsigned);
extern "C" void wcw_interp_retain_joint(uint32_t, unsigned) {}
namespace {
using namespace megamix;
using namespace megamix::revenge;
using Data = std::vector<uint8_t>;
unsigned visible = 1, selected = 0, firstType = 0;
std::array<unsigned,4> models{};

void check(bool condition, const char* what) {
    if (!condition) throw std::runtime_error(what);
}
Data readImage(const char* path, unsigned length) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    check(in && in.tellg() == length, "Unexpected cartridge size");
    Data data(length);
    in.seekg(0);
    check(bool(in.read(reinterpret_cast<char*>(data.data()), length)), "Cartridge read failed");
    return data;
}
void checkThemes(Bytes rom) {
    music::Score score;
    score.load(rom);
    check(score.pointers.size()<music::stride && music::waveData(rom).size()>0x100000 &&
          music::waveData(rom).data()==rom.data()+music::waveStart, "Invalid sample bank");
    unsigned choices=0;
    for (unsigned i=0;i<50;i++) choices |= 1u << music::choice(0xd01+i);
    check(choices==3 && score.songs[0]!=score.songs[1],"Theme variety");
    for (unsigned i=0;i<score.songs.size();++i) {
        const auto& data=score.songs[i];
        auto input=file(rom,music::entranceFiles[i]);
        check(u32(data,0)==0x215 && u32(data,4)==24 && data.size()<music::stride, "Song layout");
        for (unsigned table=0;table<3;table++) {
            for (unsigned lane=0;lane<24;lane++) {
                unsigned dst=u32(data,u32(data,12+4*table)+lane*4);
                unsigned src=u32(input,u32(input,4+4*table)+lane*4);
                if (src==0) check(dst==0, "Unexpected music lane");
                else check(dst<data.size() && std::equal(input.begin()+src,input.end(),
                             data.begin()+dst,data.end()), "Changed Revenge events");
            }
        }
        music::put(input,24,0xffffffffu);
        try {
            music::sequence(input);
        } catch (const std::runtime_error&) { continue; }
        throw std::runtime_error("Invalid channel accepted");
    }
}

// Mirror the Rev 1 loader's word order for the native entrance scripts.
// Every non-empty reel must play through Z without a second timeline.
void checkReels(Bytes nm) {
    constexpr unsigned first=0xf3eb8, table=0xf50cc, count=58;
    Data ram(table);
    for (unsigned p=first; p<table; p+=4) {
        auto command=u32(nm,0x71868+p-first);
        std::memcpy(ram.data()+p,&command,4);
    }
    unsigned present=0, cues=0;
    auto& player=reels::player;
    for (unsigned roll=0;roll<count;++roll) {
        const auto script=u32(nm,0x72a7c+12*roll);
        player.begin(nm,ram.data(),script,false);
        if (!script) {
            player.tick(true);
            check(!reels::wall.load() && !reels::viewer.load(), "Empty reel retained a frame");
            continue;
        }
        check(!player.sequence.empty(), "Invalid No Mercy entrance sequence");
        ++present;
        cues+=player.sequence.size();
        for (unsigned tick=0;tick<900;++tick) {
            player.fullscreen=(tick%100)<50;
            player.tick(true);
            const auto frame=reels::wall.load();
            check(frame && frame->rgba.size()==64*64*4 &&
                  (player.fullscreen ? reels::viewer.load()==frame : !reels::viewer.load()),
                  "Viewer and stage frames disagree");
        }
    }
    player.clear();
    check(present==42 && cues==1115, "Incomplete native reel catalogue");
}
Data nativeFile(Bytes rom, unsigned id) {
    constexpr unsigned ft = 0x16c31d8, base = 0x1bd150;
    const auto a = u32(rom, ft + (id-1)*4), b = u32(rom, ft + id*4) & ~1u;
    check((a & ~1u) < b && b <= ft-base, "Invalid No Mercy file");
    const auto bytes = rom.subspan(base + (a & ~1u), b - (a & ~1u));
    if (a & 1) return decompress(bytes);
    return {bytes.begin(), bytes.end()};
}

bool permitted(Bytes rom, unsigned command, unsigned masterIndex) {
    // Verify against the actual command -> category -> master-index lists.
    auto table = [&](unsigned p) {
        const auto ptr = u32(rom, p);
        check(ptr >= 0x80000400 && ptr < 0x80060000, "Bad category table address");
        return ptr - 0x80000000 + 0xc00;
    };
    for (unsigned p = table(0x44edc); p < 0x44edc && u16(rom, p) != 0xffff; p += 10) {
        if (u16(rom, p) != command) continue;
        for (unsigned i = 1; i <= 4; ++i) {
            const auto group = u16(rom, p + i*2);
            if (!group) continue;
            const auto start = table(0x46100 + 4*group);
            const auto bits = u16(rom, 0x44ee4 + 2*group);
            check(bits < 16, "Bad category width");
            for (unsigned j = 0; j < (1u<<bits); ++j) {
                const auto n = u16(rom, start + 2*j);
                if (n == 0xffff) break;
                if (n == masterIndex) return true;
            }
        }
    }
    return false;
}

// Verify the player-facing checklist against all four factory outfits.
// Jericho's reel overrides the music category in the entrance overlay.
void checkPresets(Bytes rom) {
    using namespace pyro;
    auto music=[&](unsigned n){ return stagePreset(u32(rom,0x72a7c+n*12+8)); };
    unsigned themes=0;
    for (unsigned n=0;n<58;++n) themes+=music(n)!=0;
    check(themes==6 && music(1)==kKane && music(33)==kTazz &&
          music(24)==kDudleys && music(52)==kOriginal2 &&
          music(53)==kDudleys && music(57)==kOriginal7, "Creator music assignments");
    unsigned assigned=0;
    for (unsigned n=1;n<=83;++n) for (unsigned type=0;type<4;++type) {
        unsigned at=u32(rom,0x47d24+16*n+4*type)-0x80000000u+0xc00;
        check(at<0x47d24 && u16(rom,at+2)==n && rom[at+4]<58,"Factory profile");
        auto effect=rom[at+5]==22 ? kJericho : music(rom[at+4]);
        auto id=u16(rom,at);
        unsigned expected=id==4 ? kKane : id==0x301 ? kJericho : id==0x303 ? kTazz :
            id==0x503 || id==0x504 ? kDudleys : id==0x606 ? kOriginal7 :
            id==0x903 && type==1 ? kOriginal2 : id==0x903 && type==2 ? kDudleys : 0;
        check(effect==expected,"Unexpected outfit preset");
        assigned+=effect!=0;
    }
    check(assigned==26,"Incomplete entrance checklist");
}

void moves(Bytes rom, Bytes donor, Data& ram) {
    // Two independent sources choose the same bat model at different
    // times. Verify both crossed strips and the donor's original CI4.
    {
        Data r(0x800000);
        const unsigned id=roster::participant(Wrestler::Sting), seat=2, type=3;
        std::memcpy(r.data()+0x133b94,&seat,4);
        std::memcpy(r.data()+0x16ae10+180+8,&seat,4);
        std::memcpy(r.data()+0xa4038+4*seat,&id,4);
        check(nm_sting_bat(r.data(),0,0,0,9)==9,"Regular Sting bat leak");
        std::memcpy(r.data()+0xa8958+4*seat,&type,4);
        check(nm_sting_bat(r.data(),11,0,0,9)==9,"Chair material");
        auto draw=nm_sting_bat(r.data(),0,0,0,9);
        check(draw!=9 && draw==nm_sting_bat(r.data(),0,1,1,9),"Opening bat");
        check(nm_sting_bat(r.data(),0,0,1,9)==9,"Bat ownership");
        auto tex=file(donor,0x403), pal=file(donor,0x402);
        for (unsigned plane=0;plane<2;plane++) {
            unsigned m;
            std::memcpy(&m,r.data()+(draw&0x7fffff)+plane*16+12,4);
            check(m>=1056 && m<0x800000,"Bat display list");
            for (unsigned i=0;i<1056;i++)
                check(r[(m-1056+i)^3]==(i<1024?tex[8+i]:pal[i-1024]),"Revenge bat material");
        }
    }
    const auto anim = nativeFile(rom, 0x1f0);
    const auto damage = nativeFile(rom, 0x1f1);
    check(anim.size() == 33640 && damage.size() == anim.size(), "Bad master table size");
    for (unsigned i = 0; i < anim.size(); ++i) {
        ram[0x15a700 + (i^3)] = anim[i];
        ram[0x162a90 + (i^3)] = damage[i];
    }
    const Data before = ram;
    unsigned exact = 0;
    for (const auto& binding : ddpBindings) {
        const auto src = ddpMotion(binding.sourceFile);
        const auto nm = nativeFile(rom, binding.nativeFile);
        check(src.size() >= 102 && nm.size() >= 102, "Missing animation");
        const bool identical = std::equal(src.begin()+4, src.end(), nm.begin()+4, nm.end());
        check(identical != binding.equivalent, "Keyframe classification mismatch");
        exact += identical;
        check(permitted(rom, binding.command, binding.masterIndex), "Command/category mismatch");
        check(nm_ddp_move(ram.data(), 0, binding.command, 123) == binding.masterIndex, "Missing binding");
        check(nm_ddp_move(ram.data(), 1, binding.command, 123) == 123, "Changed another player");
        auto& bad = ram[(0x15a700 + binding.masterIndex*2) ^ 2];
        bad ^= 1;
        check(nm_ddp_move(ram.data(), 0, binding.command, 123) == 123, "Accepted wrong table");
        bad ^= 1;
    }
    unsigned matches=0, equalKeys=0;
    for (selected=1;selected<std::size(roster::imports);++selected) {
        auto& def=roster::imports[selected];
        check(!ddpMotion(def.stage).empty() && !ddpMotion(def.salute).empty(),"Missing entrance");
        const auto moveFile=file(donor,def.moves);
        for (auto& row:pageRules) {
            const unsigned master=row.master[selected-1];
            check(permitted(rom,row.command,master),"Incompatible WCW command");
            check(nm_ddp_move(ram.data(),0,row.command,0)==master,"Missing WCW action");
            check(nm_ddp_move(ram.data(),1,row.command,123)==123,"Player leak");
            const auto offset=u16(moveFile,2*row.field);
            if (offset) {
                const auto keys=ddpMotion(0x110b+offset);
                const bool running=row.command==104 || row.command==105;
                const auto host=nativeFile(rom,0x3322+u16(anim,2*master)+running);
                check(keys.size()>=102 && host.size()>=102,"Invalid move stream");
                equalKeys+=std::equal(keys.begin()+4,keys.end(),host.begin()+4,host.end());
            }
            ++matches;
        }
        if (selected==2 || selected==4 || selected==7) {
            const auto field=selected==2 ? 0x173c : selected==4 ? 0x179e : 0x1771;
            const unsigned whip=nm_ddp_move(ram.data(),0,94,0);
            for (unsigned side=0;side<2;++side) {
                const auto src=ddpMotion(field+side);
                const auto host=nativeFile(rom,0x3322+u16(anim,2*(whip+2))+side);
                check(src.size()==host.size() && std::equal(src.begin()+4,src.end(),host.begin()+4),
                      "WCW whip continuation mismatch");
            }
        }
        const auto run=nm_ddp_move(ram.data(),0,104,0);
        const auto action=nm_finisher_action(0,104,run);
        if (selected==3 || selected==9 || selected==15) {
            check(cutter::track(action) && cutter::source(action)==0x1c1b,"Selected running neckbreaker");
            for (unsigned side=0;side<2;++side) {
                const auto src=ddpMotion(0x1c1b+side);
                const auto host=nativeFile(rom,0x33fd+side);
                check(src.size()==host.size() && std::equal(src.begin()+4,src.end(),host.begin()+4),
                      "Running neckbreaker keys");
            }
        } else if ((selected>=23 && selected<=28) || selected==36 || selected==41 || selected==43 || selected==50) {
            for (unsigned side:{0u,1u}) {
                auto cmd=104+side;
                auto routed=nm_finisher_action(0,cmd,nm_ddp_move(ram.data(),0,cmd,0));
                for (unsigned partner:{0u,1u})
                    check(cutter::track(routed+partner) &&
                          cutter::source(routed+partner)==0x110b+u16(moveFile,342+side*4+partner*2),
                          "WCW running pair disagrees with the cartridge");
            }
        } else check(action==run,"Inferred grapple got someone else's move");
    }
    selected=0;
    std::printf("Checked %u WCW page commands against the cartridge categories, %u matching lead key streams\n",matches,equalKeys);
    // An Irish whip wind-up can be shared by several unrelated moves.
    // Require both post-wind-up actors to match as well.
    const unsigned whip = nm_ddp_move(ram.data(), 0, 94, 0);
    check(whip == 0xda2, "Missing press cutter");
    for (unsigned actor = 0; actor <= 1; ++actor) {
        const auto src = ddpMotion(0x1763 + actor);
        const auto nm = nativeFile(rom, 0x3322 + u16(anim, 2*(whip+2)) + actor);
        check(src.size() >= 102 && nm.size() >= 102 &&
              std::equal(src.begin()+4, src.end(), nm.begin()+4, nm.end()),
              "Press cutter continuation mismatch");
    }
    for (auto command:{128,129}) {
        const unsigned corner=nm_ddp_move(ram.data(),0,command,0);
        check(corner==0x104a,"Corner special category");
        for (unsigned side=0;side<2;++side) {
            const auto donor=ddpMotion(0x195b+side);
            const auto host=nativeFile(rom,0x3322+u16(anim,2*corner)+side);
            check(donor.size()>=102 && donor.size()==host.size() &&
                  std::equal(donor.begin()+4,donor.end(),host.begin()+4),"Corner Cutter mismatch");
        }
    }
    for (auto route:cutter::routes) {
        selected=cutter::moves[route.pair].owner;
        check(0x3322+u16(anim,2*route.master)==route.native,"Unexpected native chain");
        const auto privateId=nm_finisher_action(0,route.command,route.master);
        check(privateId==cutter::action+2*route.pair,"Unreachable motion pair");
        check(nm_finisher_action(0x448,route.command,route.master)==route.master,"Owner leak");
    }
    selected=0;
    for (auto binding:ddpBindings) if (binding.equivalent) {
        auto id=nm_finisher_action(0,binding.command,binding.masterIndex);
        if (binding.command==230 || binding.command==235)
            check(nm_finisher_track(id,0)==0x432e,"DDP special taunt mismatch");
        else check(cutter::track(id) && cutter::source(id)==binding.sourceFile,"Variant lacks donor motion");
    }
    // The template's named special, punches, running attacks and taunts
    // must all be bound, even if a user only exercises a subset in play.
    for (unsigned command : {70, 94, 104, 155, 188, 196, 198, 200, 202,
                             209, 210, 211, 213, 214, 226, 227, 228, 230}) {
        check(nm_ddp_move(ram.data(), 0, command, 0) != 0, "Unbound template signature");
    }
    check(nm_ddp_move(ram.data(), 0, 225, 123) == 0x3e94 && permitted(rom, 225, 0x3e94), "Generic walk");
    check(nm_ddp_move(ram.data(), 0, 548, 123) == 123 && before == ram, "Unexpected command write");
    std::printf("Validated %zu commands, %u exact leading motion streams, %zu variants\n",
                std::size(ddpBindings), exact, std::size(ddpBindings) - exact);
}

// Compare what the live resolver would deliver. Keep the actor and receiver
// separate. A matching opening motion says nothing about a later hold loop.
void audit(Bytes rom, Bytes donor, Data& ram, const char* path) {
    const auto anim=nativeFile(rom,0x1f0), damage=nativeFile(rom,0x1f1);
    const auto rules=nativeFile(rom,0x1ef);
    check(rules.size()==2136*36,"Unexpected host rules");
    std::ofstream csv;
    if (path) {
        csv.open(path);
        check(bool(csv),"Cannot open audit file");
        csv<<"Wrestler,Command,Context,Revenge field,US rule,Damage row,Motion source,Lead,Receiver\n";
    }
    auto context=[](unsigned c) {
        if (c<=72 || c==287) return "Front grapple";
        if (c<=85) return "Rear grapple or counter";
        if (c<=96) return "Irish whip";
        if (c<=105) return "Running grapple";
        if (c<=142) return "Turnbuckle";
        if (c<=153) return "Apron and rope";
        if (c<=158 || (c>=236 && c<=255)) return "Ground";
        if (c<=168 || (c>=278 && c<=281)) return "Team";
        if (c<=179) return "Grapple strike";
        if (c<=185) return "Counter";
        if (c<=223) return "Strike or follow-up";
        if (c==225) return "Walk";
        if (c<=235) return "Taunt";
        return "Aerial or rope";
    };
    auto paired=[](unsigned c) {
        return c<=85 || c==104 || c==105 || (c>=108 && c<=139) ||
               c==180 || (c>=183 && c<=185) || c==287;
    };
    unsigned total=0, bound=0, imported=0, reused=0, matched=0, both=0, empty=0;
    for (selected=0;selected<std::size(roster::imports);++selected) {
        const auto& def=roster::imports[selected];
        const auto assignments=file(donor,def.moves), params=file(donor,def.moves-2);
        check(file(donor,def.moves-1).size()==279*24,"Damage table length");
        auto fill=[&](unsigned c,unsigned id) {
            uint16_t value=id;
            std::memcpy(ram.data()+((0x8fa70+2*c)^2),&value,2);
        };
        if (selected) for (auto& b:pageRules) fill(b.command,b.master[selected-1]);
        else for (auto& b:ddpBindings) fill(b.command,b.masterIndex);
        const auto before=ram;
        nm_ddp_check_moves(ram.data(),1);
        nm_ddp_check_moves(ram.data(),4);
        check(before==ram,"Changed stock profile");
        nm_ddp_check_moves(ram.data(),0);
        for (unsigned k=0;k<64;++k) {
            int from=k==0?4:k==2?0:k==21?24:(k>=10&&k<20)?int(k)-5:-1;
            auto at=(0x9fe78+k)^3;
            check(ram[at]==(from>=0?params[from]:before[at]),"Wrong profile field");
        }
        std::array<int,548> fields;
        fields.fill(-1);
        if (selected) for (auto& b:pageRules) fields[b.command]=b.field;
        else for (auto& b:ddpBindings) fields[b.command]=b.sourceIndex;
        check(fields[230]==353 && fields[235]==358,"Special taunt fields");
        if (std::string_view(def.slug)=="goldberg")
            check(u16(assignments,706)+0x110b==0x1d75 &&
                u16(assignments,706)!=u16(assignments,704),"Goldberg Special taunt");
        unsigned seen=0;
        for (unsigned p=u32(rom,0x44edc)-0x80000000+0xc00;p<0x44edc && u16(rom,p)!=0xffff;p+=10) {
            const unsigned c=u16(rom,p);
            ++seen;
            check(c<fields.size(),"Command index");
            if (path) csv<<def.name<<','<<c<<','<<context(c)<<',';
            const unsigned rule=nm_ddp_move(ram.data(),0,c,0);
            if (fields[c]<0) {
                check(!rule || (c==225 && rule==0x3e94),"Unexpected host assignment");
                if (path) csv<<",,,"<<(c==225?"Standard walk":"Host default")<<",,\n";
                continue;
            }
            ++bound;
            check(rule && permitted(rom,c,rule),"Missing or illegal host rule");
            const auto damageIndex=u16(damage,rule*2);
            check(damageIndex<rules.size()/36,"Out-of-range combat rule");
            const unsigned src=u16(assignments,fields[c]*2);
            if (path) csv<<fields[c]<<','<<rule<<','<<damageIndex<<',';
            const auto routed=nm_finisher_action(0,c,rule);
            check(nm_finisher_action(0x448,c,rule)==rule,"Redirect escaped to opponent");
            if (!src) {
                check(rule==routed,"Empty donor row redirected");
                ++empty;
                if (path) csv<<"No donor assignment,,\n";
                continue;
            }
            const bool pair=paired(c), running=c==104 || c==105;
            const bool local=cutter::track(routed), alias=routed!=rule && !local;
            bool exact=true;
            if (path) csv<<(local?"Revenge":alias?"Shared No Mercy":"No Mercy");
            for (unsigned side=0;side<=unsigned(pair);++side) {
                const unsigned wanted=u16(assignments,2*(fields[c]+side));
                auto donorKeys=wanted?ddpMotion(0x110b+wanted):Bytes{};
                const unsigned track=routed==rule ? 0x3322+u16(anim,rule*2)+running+side :
                    nm_finisher_track(routed,running+side);
                Data host;
                Bytes played;
                if (local) {
                    check(cutter::track(track),"Missing private role");
                    played=ddpMotion(cutter::source(track));
                } else {
                    check(track>=0x3322 && track<0x4474,"Missing native role");
                    host=nativeFile(rom,track);
                    played=host;
                }
                const bool same=donorKeys.size()>=102 && played.size()==donorKeys.size() &&
                    std::equal(donorKeys.begin()+2,donorKeys.end(),played.begin()+2);
                if (!side) matched+=same;
                exact &= same;
                if (path) csv<<','<<(same?"Exact":wanted?"Different":"Unassigned");
                if ((alias || local || c==230 || c==235) && !same) {
                    std::fprintf(stderr,"Unexpected redirect %s command %u side %u wanted %x got %x\n",
                        def.name,c,side,wanted+0x110b,track);
                    check(false,"Redirect changed the requested keys");
                }
            }
            if (path) csv<<(pair?"":",")<<'\n';
            imported+=local;
            reused+=alias;
            both+=pair && exact;
        }
        check(seen==157,"Command inventory changed");
        total+=seen;
    }
    selected=0;
    if (path) { csv.close(); check(bool(csv),"Audit write failed"); }
    std::printf("Audit: %u rows, %u bindings, %u empty, %u donor, %u reused, %u exact leads, %u exact pairs\n",
        total,bound,empty,imported,reused,matched,both);
}

void finisher(Bytes rom,Data& ram) {
    for (auto command : {70u,72u}) {
        auto original=nm_ddp_move(ram.data(),0,command,0);
        auto action=nm_finisher_action(0,command,original);
        check(action==cutter::action && original==0x884,"Front special was not expanded");
        check(nm_finisher_action(0x448,command,original)==original,"Other wrestler lost neckbreaker");
        check(nm_finisher_action(0,command,0x111)==0x111,"Unrelated rule was expanded");
        check(nm_finisher_action(0,94,original)==original,"Irish whip changed");
        check(!nm_finisher_track(original,0) && nm_finisher_track(action,2)==0x2dde,"Track bounds");
        for (unsigned side=0; side<2; ++side) {
            const auto id=nm_finisher_track(action,side);
            check(id==cutter::action+side && cutter::track(id),"Missing paired anim");
            const auto src=file(rom,0x156e + side);
            const auto keys=ddpMotion(cutter::source(id));
            check(std::equal(src.begin(),src.end(),keys.begin(),keys.end()),"Donor key mismatch");
            const auto at=nm_finisher_events(ram.data(),id)-0x80000000;
            check(at==cutter::events+16*side,"Effect slots alias");
            auto byte=[&](unsigned n){return ram[(at+n)^3];};
            if (!side) check(byte(0)==8 && byte(2)==35 && byte(4)==93,"Attack event timing");
            else check(byte(0)==40 && byte(1)==27 && byte(2)==40,"Fall impact timing");
        }
    }
    check(!nm_finisher_events(ram.data(),0x37d6),"Native event row intercepted");
}

void graphics(Data& ram) {
    // Minimal live-node fixture. Dummy pointers and counts must be restored.
    constexpr unsigned nodes = 0x210000;
    auto put = [&](unsigned pos, uint32_t value) { std::memcpy(&ram[pos], &value, 4); };
    auto get = [&](unsigned pos) {
        uint32_t value;
        std::memcpy(&value, &ram[pos], 4);
        return value;
    };
    auto scalar = [&](unsigned pos, float value) { put(pos, std::bit_cast<uint32_t>(value)); };
    scalar(0x62b50, 170.f);
    scalar(0x62b54, 40.f);
    scalar(0x62b5c, 25.f);
    scalar(0x62b60, -40.f);
    for (unsigned i = 1; i < 4 * 28; ++i) {
        const unsigned actor = 0x91cc0 + i*0xdc, node = nodes + i*0xb8;
        for (unsigned j = 0; j < 4; ++j) scalar(actor+0x5c+20*j, 1.f);
        scalar(actor+0x5c+48, float(i % 28));
        if (i%28==2) scalar(actor+0x5c+52,4.f);
        // Exercise a template without separate neck and hair nodes.
        if (i == 4 || i == 20) continue;
        put(actor+0x14, node|0x80000000u);
        put(node+4, actor|0x80000000u);
        put(node+8, 0x80000008);
        put(node+44, 0x00010002);
        put(node+48, 0x80000010);
        put(node+52, 0x80000018);
    }
    const auto before = ram;
    nm_ddp_draw_begin(ram.data(), 7);
    nm_ddp_draw_end(ram.data());
    check(before == ram, "Bad parity modified memory");
    for (unsigned mask : {0u, 1u, 2u, 8u, 15u}) {
      visible = mask;
      for (unsigned parity = 0; parity < 2; ++parity) {
        megamix::layers::entrance=(parity!=0);
        nm_ddp_draw_begin(ram.data(), parity);
        for (unsigned player = 0; player < 4; ++player) {
            const unsigned start = 0x79d000 + 0x600*(player*2+parity);
            const unsigned verts = (player == 3 ? 0x768400 : 0x7b0000 + 0x5200*player) + 0x2900*parity;
            struct Binding { unsigned matrix, shade, uv; };
            std::array<std::map<uint64_t, Binding>, 21> meshes;
            unsigned count = 0;
            std::array<unsigned, 4> tex{}, palette{};
            for (unsigned part = 1; part < 28; ++part) {
                const auto dl = get(nodes + (player*28+part)*0xb8 + 52);
                if (!player && (part == 4 || part == 20)) {
                    check(!dl, "Wrote absent attachment node");
                    continue;
                }
                if (!(mask & (1u<<player))) {
                    check(dl == 0x80000018, "Another player's material changed");
                    continue;
                }
                if (part >= 20 || part == 4 || (parity && part==2)) { check(!dl, "Unexpected standalone attachment"); continue; }
                unsigned address = dl - 0x80000000;
                // Decode actual draw commands. A head draw must also submit
                // the connector and hair without relying on optional nodes.
                for (unsigned piece = 0; piece < (part == 5 ? 3u : parity && part==3 ? 2u : 1u); ++piece) {
                    const unsigned id = part == 5 ? std::array{4u, 20u, 5u}[piece] : parity && part==3 ? 2+piece : part;
                    unsigned matrix = 0;
                    for (;;) {
                        check(address >= start && address < start+0x600, "Script outside active parity");
                        const auto op = get(address), arg = get(address+4);
                        address += 8;
                        if (op >> 24 == 0xde) {
                            const unsigned page=0x790000-player*0x10000;
                            check(arg>=page && arg<page+0x8400, "Wrong costume material");
                            check(op == (id == part ? 0xde010000u : 0xde000000u), "Bad material link");
                            if (player == 1 && (id == 2 || id == 3)) {
                                for (unsigned cmd = arg; cmd < arg + 16*8; cmd += 8) {
                                    if (get(cmd) == 0xfd100000) palette[id] = get(cmd+4);
                                    if (get(cmd) == 0xfd500000) tex[id] = get(cmd+4);
                                }
                                check(tex[id] >= page && tex[id]+2048 <= page+0x8400 &&
                                      palette[id] == tex[id]+2048, "Invalid diamond texture");
                            }
                            break;
                        }
                        if (op == 0xdc38000e) { matrix = arg; continue; }
                        if (op == 0xdb0c0000) continue;
                        check(op >> 24 == 1 && matrix, "Invalid joint script");
                        const unsigned n = (op >> 12) & 0xff;
                        check(n && n <= 32 && arg >= verts && arg <= verts+0x2900-16*n, "Vertex outside parity");
                        for (unsigned p = arg; p < arg+16*n; p += 16) {
                            const uint64_t xyz = (uint64_t(get(p)) << 32) | get(p+4);
                            meshes[id][xyz] = {matrix, get(p+12), get(p+8)};
                            ++count;
                        }
                    }
                }
            }
            if (!(mask & (1u<<player))) continue;
            check(count == (player==3 ? 582 : 567), "Incomplete DDP geometry");
            if (player == 1) {
                for (unsigned i = 0; i < 10*64; i += 4)
                    check(get(tex[2]+i) == get(tex[3]+22*64+i), "Diamond texture seam");
                for (unsigned i = 0; i < 32; i += 4)
                    check(get(palette[2]+i) == get(palette[3]+i), "Diamond palette seam");
            }
            // Same bind position + identical matrix address guarantees the
            // weld holds for every animated pose, including intermediate ones.
            unsigned front = 0;
            auto seam = [&](unsigned a, unsigned b, unsigned bone, unsigned expected) {
                unsigned matched = 0;
                for (const auto& [xyz, v] : meshes[a]) {
                    auto it = meshes[b].find(xyz);
                    if (it == meshes[b].end()) continue;
                    const auto target = nodes + (player*28+bone)*0xb8 + 0x38 + parity*0x40;
                    check(v.matrix == target && it->second.matrix == target, "Split joint seam");
                    if (a == 2 && int16_t(xyz >> 16)==19)
                        check(int16_t(xyz>>32)==40+parity*2,"Chest weight missing or applied twice");
                    if (a == 2) check(v.shade == it->second.shade, "Split shirt lighting");
                    if (a == 2 && player == 1)
                        check(uint16_t(v.uv) + 22*32 == uint16_t(it->second.uv), "Split shirt T");
                    if (a == 2 && int16_t(xyz >> 16) > 0) {
                        if (player==1) check(v.uv + 22 * 32 == it->second.uv, "Split diamond logo UV");
                        ++front;
                    }
                    ++matched;
                }
                check(matched == expected, "Wrong number of welded positions");
            };
            seam(1, 2, 1, 8);
            seam(2, 3, 3, 8);
            check(front == 4, "Missing DDP logo edge");
            seam(3, 4, 3, 8);
            seam(4, 5, 5, 4);
            seam(4, 20, 5, 6);
            seam(5, 20, 5, 11);
        }
        nm_ddp_draw_end(ram.data());
        check(std::equal(ram.begin(), ram.begin()+0x760000, before.begin()), "Guest nodes changed");
        check(std::equal(ram.begin()+0x7a0000, ram.begin()+0x7b0000, before.begin()+0x7a0000),
              "Arena memory changed");
        check(std::equal(ram.begin()+0x7c0000, ram.end(), before.begin()+0x7c0000),
              "High expansion memory changed");
      }
    }
    megamix::layers::entrance=false;
    // Decode the actual uploaded material banks. Compare at the same RAM
    // address so rebasing a texture pointer cannot register as new gear.
    visible=15;
    for (unsigned i=0;i<std::size(roster::imports);++i) {
        for (unsigned slot=0;slot<4;++slot) models[slot]=(i+slot)%std::size(roster::imports);
        std::array<Data,4> outfits;
        for (firstType=0;firstType<4;++firstType) {
            std::fill(ram.begin()+0x790000,ram.begin()+0x798400,0);
            nm_ddp_draw_begin(ram.data(), firstType&1);
            if (roster::imports[i].source==0x10b) {
                // Decode the actual collar submission for all four outfits.
                // Every cap edge must stay coincident with the open strip.
                const unsigned dl=get(nodes+5*0xb8+52)&0x7fffff;
                check(get(dl+24)==0xdc38000e && get(dl+28)==nodes+3*0xb8+0x38+(firstType&1)*0x40,
                      "Bulldog shoulder joint");
                check(((get(dl+40)>>12)&255)==17,"Bulldog shoulder vertex count");
                const unsigned start=get(dl+44);
                constexpr unsigned rim[]={0,3,2,5,7,6,4,1};
                for (unsigned j=0;j<8;++j) {
                    const unsigned a=start+rim[j]*16,b=start+(9+j)*16;
                    check(get(a)==get(b) && get(a+4)==get(b+4) && get(a+12)==get(b+12),
                          "Bulldog collar position or shade");
                }
                const auto material=get(dl+52);
                bool culled=false;
                unsigned triangles=0;
                for (unsigned a=material;a<material+512;a+=8) {
                    if (get(a)==0xdf000000) break;
                    if (get(a)==0xd9ffffff && get(a+4)==0x400) culled=true;
                    if (get(a)>>24==6) {
                        check(culled,"Bulldog inward faces");
                        triangles+=2;
                    }
                }
                check(triangles==22,"Missing Bulldog collar surface");
            }
            outfits[firstType].assign(ram.begin()+0x790000,ram.begin()+0x798400);
            for (unsigned j=0;j<firstType;++j)
                check((outfits[j]==outfits[firstType])==(roster::resolve(roster::menuId(i))==Wrestler::Wrath),
                      "Unexpected WCW outfit variant");
            nm_ddp_draw_end(ram.data());
            check(std::equal(ram.begin(),ram.begin()+0x760000,before.begin()),"WCW scene nodes changed");
        }
    }
    models={};
    firstType=0;
    std::puts("Checked outfits including Wrath’s single surviving kit in mixed four-player draws");
    // A Championship close-up with the face behind the chest in the
    // sorted list. Both meshes still issue their own matrix loads.
    visible=1;
    const unsigned head=get(0x91cc0+5*0xdc+20), chest=get(0x91cc0+3*0xdc+20);
    check(nm_ddp_joint_needed(0x80091cc0+14*0xdc), "Offscreen knee");
    check(!nm_ddp_joint_needed(0x80091cc1+14*0xdc) &&
          !nm_ddp_joint_needed(0x80091cc0+29*0xdc), "Foreign joint");
    put(0x457a4,0x00170000);
    put(0x61d40,head);
    put(0x61d44,chest);
    auto links=[&](unsigned count) {
        put(0x619b4,count<<16);
        nm_ddp_draw_begin(ram.data(),0);
        auto res=std::pair{get((head&0x7fffff)+52),get((chest&0x7fffff)+52)};
        nm_ddp_draw_end(ram.data());
        return res;
    };
    auto normal=links(1);
    check(normal.first && normal.second && normal.first!=normal.second, "Missing material");
    check(links(2)==std::pair{normal.second,normal.first}, "Chin obscured by chest");
    put(0x61d40,chest);
    put(0x61d44,head);
    check(links(2)==normal, "Changed correct face ordering");
    // The cutaway uses two alternating task pages, and must not leak
    // material links, allocate guest players or survive a skipped shot.
    models[0]=2;
    layers::entrance=true;
    for (unsigned t:{0u,1u,30u,layers::escortTicks-1}) {
        const unsigned parity=t&1, page=0x7e0000+parity*0x10000;
        const auto old=ram;
        layers::corridorFrame=int(t);
        nm_ddp_draw_begin(ram.data(),parity);
        const unsigned link=get((chest&0x7fffff)+52)&0x7fffff;
        check(get(link)==0xde000000 && get(link+4)==page+64 &&
              get(page+64)==0xdc38000e && get(page+68)==page,"Escorts detached");
        unsigned triangles=0, pieces=0, end=page+64;
        for (;end<page+0x4000;end+=8) {
            auto cmd=get(end), data=get(end+4);
            if (cmd==0xdf000000) break;
            if (cmd>>24==1) check(data>=page+0x4000 &&
                data+16*((cmd>>12)&255)<=page+0x10000,"Escort vertex page");
            if (cmd==0xde000000) {
                ++pieces;
                check(data>=0x700000 && data+160<0x750000,"Material reference escaped");
                bool done=false;
                for (unsigned pos=data;pos<data+1024 && pos+8<=0x750000;pos+=8) {
                    unsigned op=get(pos)>>24;
                    if (op==0xfd) check(get(pos+4)>=0x700000 && get(pos+4)<0x750000,"Backstage CI pointer");
                    if (op==5 || op==6) triangles+=op-4;
                    if (op==0xdf) { done=true; break; }
                }
                check(done,"Unterminated backstage list");
            }
        }
        check(end<page+0x4000 && pieces==41+13+2*22 && triangles>1400, "Incomplete corridor");
        nm_ddp_draw_end(ram.data());
        const unsigned other=page^0x10000;
        check(std::equal(ram.begin()+other,ram.begin()+other+0x10000,old.begin()+other) &&
              std::equal(ram.begin(),ram.begin()+0x700000,old.begin()) &&
              std::equal(ram.begin()+0x750000,ram.begin()+0x760000,old.begin()+0x750000) &&
              (!t || std::equal(ram.begin()+0x700000,ram.begin()+0x750000,old.begin()+0x700000)),
              "Escort page spill");
    }
    layers::corridorFrame=-1;
    layers::entrance=false;
    models[0]=0;
    const auto released=ram;
    check(links(2)==normal && std::equal(ram.begin()+0x7e0000,ram.end(),
          released.begin()+0x7e0000), "Corridor remained active");
}
}

namespace megamix {
unsigned importModel(const uint8_t*,unsigned i){return models.at(i);}
unsigned importMoves(unsigned){return selected;}
bool usesDdpMoves(unsigned p) { return p == 0; }
unsigned ddpAttire(const uint8_t*, unsigned p) { return (p+firstType)%4; }
bool drawDdp(unsigned p) { return (visible & (1u<<p)) != 0; }
}

int main(int argc, char** argv) try {
    check(argc == 3 || argc==4, "Expected canonical Revenge USA and No Mercy USA Rev 1 z64 paths");
    const auto donor = readImage(argv[1], 0x1000000);
    const auto nm = readImage(argv[2], 0x2000000);
    checkThemes(donor);
    check(u32(nm, 0x3b) == 0x4e573445 && nm[0x3f] == 1, "Expected No Mercy USA Rev 1");
    checkReels(nm);
    checkPresets(nm);
    const auto wcw = reels::emblem(donor, reels::Brand::Wcw);
    const auto nwo = reels::emblem(donor, reels::Brand::Nwo);
    const auto wolfpac = reels::emblem(donor, reels::Brand::Wolfpac);
    check(wcw && nwo && wolfpac && wcw->rgba.size()==64*64*4 &&
          nwo->rgba!=wolfpac->rgba && wcw->rgba!=nwo->rgba, "Missing or duplicate entrance badge");
    // Root plus 19 joints, signed XY bind pivots, solve order and parents.
    check(std::equal(donor.begin()+0x313c0, donor.begin()+0x31410, nm.begin()+0x48ad0),
          "Different bind skeleton, explicit retargeting required");
    check(!loadRevengeDdp(Bytes(donor).first(0x8000)), "Accepted truncated donor");
    check(loadRevengeDdp(donor), "Failed to load DDP");
    check(ddpMoveset().size() == 1526 && ddpParameters().size() == 64 &&
          ddpDamage().size() == 6696 && ddpMotion(0).empty(), "Invalid profile");
    Data ram(0x800000);
    moves(nm, donor, ram);
    audit(nm,donor,ram,argc==4?argv[3]:nullptr);
    finisher(donor,ram);
    check(loadBackstage(nm),"Invalid security or hallway");
    graphics(ram);
    std::puts("DDP tests passed");
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "DDP verification failed: %s\n", e.what());
    return 1;
}
