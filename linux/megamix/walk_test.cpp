#include "cutter.h"
// Standalone state-machine tests. No game, cartridge data or video device needed.
#include <array>
#include <cassert>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include "megamix/pyro.h"
#include "megamix/media.h"
#include "megamix/entrance_frame.h"
#include "megamix/registry.h"
#include "megamix/roster.h"
#include "megamix/revenge.h"
#include "megamix/walk.h"

namespace {
std::array<uint8_t, 8*1024*1024> ram;
std::array<uint8_t, 4+98*74> sample;
std::array<uint8_t, 4+98*64> finale;
unsigned phase, tick, stops, switches, drained, cleared;
bool ddp, useNitro, useHavoc;
std::vector<unsigned> reactions;
constexpr unsigned actor = 0x280000;
void set(unsigned index, uint32_t value) {
    std::memcpy(ram.data()+index, &value, 4);
}
uint32_t readWord(unsigned index) {
    uint32_t value;
    std::memcpy(&value, ram.data()+index, 4);
    return value;
}
uint16_t anim() {
    return uint16_t(readWord(actor+0x2f0));
}
float position(unsigned index) {
    return std::bit_cast<float>(readWord(index));
}
void update(unsigned state) {
    recomp_context ctx{};
    ctx.r4 = state;
    nm_walk_begin(ram.data(), &ctx);
    nm_walk_draw(ram.data());
    nm_walk_title(ram.data());
}
}

namespace megamix::media {
int audio=-1;
bool visible=false;
int clockTick() {return audio;}
bool movieReady() {return audio>=0;}
void select(std::string_view clip,bool show,bool stage,bool) {
    assert(clip=="kane" && stage);
    visible=show;
}
}
namespace megamix {
bool isDdp(unsigned player) { return ddp && player == 0; }
static bool january=false, beach=false, december=false;
bool isStarrcade(){return december;}
bool isBash(){return beach;}
bool backstageReady(){return true;}
bool isSouledOut(){return january;}
bool isHavoc(){return useHavoc;}
bool isNitro() { return useNitro; }
std::span<const uint8_t> ddpMotion(unsigned file) {
    if (file==0x156e || file==0x156f) {
        static std::vector<uint8_t> lead(4+98*57),fall(4+98*33);
        lead[3]=112; fall[3]=64; fall[0]=0x65; fall[1]=0xff;
        return file==0x156e ? lead : fall;
    }
    if (file == 0x1d11 || file==0x1d14) return sample;
    if (file == 0x1d15) {
        static std::array<uint8_t,4+98*32> v{};
        v[3]=62;
        return v;
    }
    for (auto& slot:roster::imports) {
        if (slot.stage==file) return sample;
        if (slot.salute==file) return finale;
    }
    return {};
}
}

extern "C" {
void nm_megamix_entrance(uint8_t*, unsigned, unsigned, unsigned p, unsigned t, unsigned,
                         const recomp_context* ctx) {
    assert(bool(p) == bool(ctx));
    phase = p;
    tick = t;
    if (!p) ++stops;
}
void func_80017568(uint8_t*,recomp_context* c) {
    reactions.push_back(c->r4);
    c->r4=0; // the guest script's registers must survive
}
void func_8001E7A4(uint8_t*, recomp_context* c) { assert(c->r4 == 1); ++switches; }
static unsigned contacts;
void func_80021B10(uint8_t*,recomp_context* c) {
    if (c->r5==3) {
        assert(c->r4==0x80361000);
        std::memset(ram.data()+0x361000,0,84*16);
        return;
    }
    assert(c->r4==0x80360000 && c->r5==0);
    std::memset(ram.data()+0x360000,0,84*16);
    if (contacts==24) assert(position(0x84414+2*40+4)==-29);
    if (contacts==58) assert(position(0x84414+2*40+4)==0);
    ++contacts;
}
void func_8002173C(uint8_t*, recomp_context* c) { assert(!c->r4); }
void func_8011D2F8(uint8_t* r, recomp_context* c) { assert(c->r4 == r[0xbd5a0 ^ 3]); }
void func_80011A54(uint8_t*, recomp_context* c) {
    assert(nm_motion_private(c->r4) || c->r4 == 0x43e4 || (c->r4>=0x6d36 && c->r4<=0x6d74) || c->r4 == 0x442e || c->r4==0x43cf || c->r4==0x2dde);
    c->r2 = c->r4 == 0x43e4 ? 259 : 126;
}
void func_80013EB0(uint8_t*, recomp_context* c) { assert(c->r4 < 4); ++cleared; }
void func_80012B24(uint8_t* r, recomp_context* c) {
    ++drained;
    r[(0x69f20+c->r4*0xc0+3)^3] = 0;
}
}

int main() {
    for (unsigned i=0;i<10;++i) {
        assert(megamix::flatAisle(i,false)==(i!=0 && i!=2));
        assert(megamix::flatAisle(i,true));
    }
    set(0x106128, 0x80000000+actor);
    set(0xa4038, 4);
    set(0x1066dc, 8);
    set(0x9ed18, 286);
    set(0xa4038, 2); // unrelated profiles retain their stock route
    ram[0xbd5a0 ^ 3] = 1;
    update(5);
    assert(phase == 5 && !switches);
    update(29);
    update(29);
    assert(stops == 1);

    set(0xa4038, 4);
    ram[0xbd5a0 ^ 3] = 0;
    set(0x133c30, 125);
    update(3);
    assert(phase == 3 && !tick);
    assert(readWord(0x133c30) == (megamix::pyro::extended() ? 170 : 125));
    update(4);
    assert(phase == 4 && !tick);
    set(0x9ed18,286);
    update(5);
    assert(phase == 6 && !tick && switches == 1 && anim() == 0x4468);
    assert(position(actor+0x258) > 100);
    unsigned climbs=0, over=0;
    set(0x8400c,0x80360000);
    set(0x84414+84,0x40000000);
    unsigned mat = 0;
    bool drop = false;
    for (int i=0; i<1200 && !readWord(0xa10d4); ++i) {
        update(5);
        assert(anim()!=0x2e4d && readWord(0x84414+84)==0x40000000);
        if (anim()==0x2f5c) {
            assert(climbs==24 && position(actor+0x258)==90 && position(actor+0x25c)==261);
            ++over;
        }
        if (anim()==0x2e51) {
            ++climbs;
            assert(position(actor+0x25c)==332 && position(actor+0x258)==0);
            set(0x69f24, 0x2e510018);
            for (unsigned j=0; j<19; ++j) {
                set(0xa11d4+0x7c*j, std::bit_cast<uint32_t>(181.f+j));
            }
        }
        if (phase == 6 && anim() == 0x4468) {
            if (!climbs) assert(std::abs(position(0x104478)) <= 72);
            else {
                assert(position(actor+0x258) == 90.f);
                for (unsigned j=0; j<19; ++j) assert(position(0xa11d4+0x7c*j) == 91.f+j);
                assert(!readWord(0xa11d4+19*0x7c));
                ++mat;
            }
        }
        if (phase == 7 && tick == 228) drop = anim() == 0x43e4;
    }
    assert(climbs==24 && over==58 && contacts==59 && mat==66 && drop && readWord(0xa10d4) == 2);
    set(0xa10d4, 0x80);
    update(5);
    assert(readWord(0xa10d4) == 0x80); // never defeat Start
    update(29);
    assert(stops == 2);

    ddp = true;
    set(0xa10d4, 0);
    set(0x1066dc, 4);
    set(0x9ed18, 0);
    sample[3] = 147;
    sample[4] = 0xab;
    sample[4+98] = 0xcd;
    update(4);
    assert(readWord(0x9ed18) == 210);
    for (unsigned i=0; i<56; ++i) update(5);
    assert(anim() == 0x6d11);
    assert(nm_motion_private(0x6d11) && nm_motion_private(0x6d36));
    assert(!nm_motion_private(0x4310) && !nm_motion_private(0x432e));

    constexpr unsigned slot = 0x69f20;
    recomp_context ctx{};
    ctx.r5 = 0x4468;
    assert(!nm_motion_frame(ram.data(), &ctx, 1));
    ctx.r5 = 0x6d11;
    set(slot+8, 0x80100000);
    set(slot+0x14, 100);
    ram[(slot+3)^3] = 1;
    assert(nm_motion_frame(ram.data(), &ctx, 1));
    assert(drained == 1 && !readWord(slot+0x14) && ram[0x100000^3] == 0xab);
    set(slot+4, 0x6d110001);
    assert(nm_motion_frame(ram.data(), &ctx, 0) && ram[0x100000^3] == 0xcd);
    ctx.r4 = 0x6d11;
    assert(nm_motion_header(&ctx, 0) && ctx.r2 == 147);
    sample[3] = 0;
    assert(nm_motion_header(&ctx, 0) && !ctx.r2);
    ctx.r4 = 0;
    assert(nm_motion_frame(ram.data(), &ctx, 1) && ram[0x100000^3] == 0xcd);
    assert(nm_motion_seek(ram.data(), &ctx) && ram[0x100000^3] == 0xcd);
    ctx.r4 = 0x6d11;
    sample[3] = 147;
    ddp = false;
    nm_walk_stop(ram.data(),&ctx);
    assert(stops == 3);
    // Rebellion returns to dialogue on the same overlay. A cached 6D11
    // is rewound through 80012994 after the entrance has released player 1.
    // The first action of the next role still belongs to the cartridge.
    set(0x457a4,0x00170017);
    set(0xa872c,0x2a);
    set(slot+4,0x6d11001b);
    assert(nm_motion_header(&ctx, 0) && ctx.r2==147);
    ctx.r4=0;
    ctx.r5=0x6d11;
    ctx.r6=0;
    assert(nm_motion_seek(ram.data(), &ctx));
    assert(readWord(slot+4)==0x6d11ffff && ram[0x100000^3]==0xab);
    assert(!cleared && nm_motion_status(ram.data(),&ctx));
    ctx.r6=3;
    assert(nm_motion_seek(ram.data(), &ctx) && ram[0x100000^3]==0xcd);
    sample[4+73*98]=0xef;
    ctx.r6=146;
    assert(nm_motion_seek(ram.data(), &ctx) && ram[0x100000^3]==0xef);
    ctx.r6=300;
    assert(nm_motion_seek(ram.data(), &ctx) && ram[0x100000^3]==0xef);
    ctx.r5=0x2dde;
    assert(!nm_motion_seek(ram.data(), &ctx) && !cleared);
    set(slot+4,0x2dde0001);
    assert(!nm_motion_status(ram.data(),&ctx));
    assert(!nm_motion_frame(ram.data(),&ctx,0));

    // Only DDP's model in Superstar Select can borrow the celebration.
    // The preview follows his sideways step without editing the ring clip.
    finale[3]=126;
    finale[10]=0x64;
    finale[11]=80;
    for (unsigned screen : {0x1a,0x1b}) for (unsigned action : {0xe3,0xe4,0xe5}) {
        set(0x457a4,screen<<16);
        set(0x106128,0x80000000+actor);
        set(0x1064b0,0xd01);
        ctx.r4=0x80000000+actor;
        ctx.r5=action;
        assert(nm_motion_resolve(ram.data(),&ctx) && ctx.r2==0x6d36);
        ctx.r5=ctx.r2;
        ctx.r4=0;
        assert(nm_motion_frame(ram.data(), &ctx, 1));
        assert(uint16_t(readWord(0x100004))==0x6414 && finale[11]==80);
        ctx.r4=0x80000000+actor;
        ctx.r5=action;
        set(0x1064b0,1);
        assert(!nm_motion_resolve(ram.data(),&ctx));
    }
    // A second actor may have a different current buffer. Re-seeking
    // the unscaled ring action must neither reuse the preview crop nor
    // write to the first actor's buffer or a fifth slot.
    constexpr unsigned second=slot+0xc0;
    set(second,0x0101);
    set(second+4,0x44680018);
    set(second+12,0x80101000);
    ctx.r4=1;
    ctx.r5=0x6d36;
    ctx.r6=0;
    assert(nm_motion_seek(ram.data(), &ctx));
    assert(drained==2 && cleared==1 && readWord(second+4)==0x6d36ffff);
    assert(uint16_t(readWord(0x101004))==0x6450 && uint16_t(readWord(0x100004))==0x6414);
    ctx.r4=4;
    assert(nm_motion_seek(ram.data(),&ctx) && !readWord(slot+4*0xc0+4));
    assert(nm_motion_frame(ram.data(),&ctx,1) && !readWord(slot+4*0xc0+4));
    assert(cleared==1);
    set(0x457a4,0x2a0000);
    set(0x1064b0,0xd01);
    assert(!nm_motion_resolve(ram.data(),&ctx));
    ctx.r4=0x6d11;
    ctx.r5=0x6d11;

    // The ordinary wrestler cannot select a private motion. Its cartridge
    // ID must still use the stock decoder, including in a later exhibition.
    set(0xa4038, 1);
    update(3);
    update(4);
    assert(!nm_motion_resolve(ram.data(), &ctx));
    ctx.r4=ctx.r5=0x4468;
    set(slot+4,0x44680000);
    assert(!nm_motion_header(&ctx, 0));
    ctx.r4 = 0;
    assert(!nm_motion_frame(ram.data(), &ctx, 1));
    assert(!nm_motion_status(ram.data(), &ctx));
    set(0x106370, 1);
    set(0x1066dc, 8);
    set(0x9ed18, 286);
    update(5);
    assert(phase == 5 && switches == 1);
    update(29);

    set(0x106370, 0);
    set(0xa4038, 0x0303);
    set(0x133c30, 345);
    for (int i=0; i<=315; ++i) update(3);
    assert(readWord(0x133c30) == 345);
    update(29);

    // Other stages should dispatch at their own original times.
    ram[0xbd5a0 ^ 3] = 2;
    set(0x133c30, 345);
    for (int i=0; i<=315; ++i) update(3);
    assert(readWord(0x133c30) == 345);
    update(29);

    // Tazz has a faster 32-tick gait. His forward boot should draw the
    // body down on a slope. A corrupt pose must never throw it off the ramp.
    set(actor+0x2f4, 0x44710000);
    set(0x9ed18, 286);
    set(0x1066dc, 8);
    for (unsigned j : {8u,15u}) {
        set(0xa1130+j*0x7c+16, std::bit_cast<uint32_t>(13.f));
        set(0xa1130+j*0x7c+20, std::bit_cast<uint32_t>(-20.f));
    }
    update(5);
    assert(phase==6 && anim()==0x4471);
    set(0x1044a4,std::bit_cast<uint32_t>(2110.f));
    set(0x133aa0,0x80105900);
    nm_walk_camera(ram.data());
    assert(position(0x133aa0+0x54)==2110.f && position(0x1338e0+0x54)==0.f);
    const float height=position(actor+0x258);
    assert(height<121.5f && height>115.f);
    set(0xa1130+8*0x7c+16, 0x7fc00000);
    update(5);
    assert(std::abs(position(actor+0x25c)-2105.2f)<.01f);
    assert(std::abs(position(actor+0x258)-height)<3.f);
    update(29);
    set(actor+0x2f4, 0);

    ram[0xbd5a0 ^ 3] = 0;
    useNitro = ddp = true;
    set(0xa4038,0xd01);
    finale[3] = 126;
    set(0x9ed18, 0);
    update(3);
    assert(readWord(0x133c30) == 240);
    assert(position(0x10447c) > 240 && position(0x104480) < -500);
    update(4);
    assert(readWord(0x9ed18) == 210);
    unsigned approach = 0, diamonds = 0, runs = 0;
    float lastDepth = 0;
    for (int i=0; i<750 && !readWord(0xa10d4); ++i) {
        // This profile reaches the title before the engine tick would.
        set(0x9ed18, i < 200 ? i : i <= 279 ? i+56 : 257);
        set(0x106260, 42);
        update(5);
        const float z = position(actor+0x25c);
        const uint16_t frame = uint16_t(readWord(actor+0x2f4));
        if (phase == 5) {
            assert(!position(actor+0x258));
            if (anim() == 0x4468) {
                assert(frame == approach % 39);
                if (approach) assert(lastDepth - z == 4);
                ++approach;
            } else if (anim() == 0x6d11) {
                assert(frame == diamonds);
                assert(nm_walk_diamond_frame(ram.data()) == frame);
                ++diamonds;
            }
            if (i >= 279) assert(readWord(0x9ed18) == 256 && !readWord(0x106260));
            lastDepth = z;
        } else if (phase == 6 && anim() == 0x4473) {
            assert(i == 347 + int(runs));
            assert(!position(actor+0x258));
            assert(frame == runs % 18);
            assert(!runs ? z == lastDepth+2300 : lastDepth-z == 12);
            assert(std::abs(position(0x104478)) <= 72);
            lastDepth = z;
            ++runs;
        } else if (phase == 7) {
            assert(anim() == 0x6d36);
        }
    }
    assert((reactions==std::vector<unsigned>{0x47,0x47,0x48}));
    assert(approach == 200 && diamonds == 147 && runs == 108);
    assert(lastDepth == 362 && phase == 7 && readWord(0xa10d4) == 2);
    update(29);

    // Attires 2 and 4 share an empty stage and a cable descent.
    // Complete the first entrance, then skip during the second descent.
    for (unsigned type : {1u,3u}) {
        set(0xa4038,megamix::roster::participant(megamix::Wrestler::Sting));
        set(0xa8958,type);
        set(0xa10d4,0);
        reactions.clear();
        update(3);
        update(4);
        float last=2000;
        unsigned count=0;
        for (int i=0;i<490 && !readWord(0xa10d4);i++) {
            update(5);
            if (phase==5) assert(position(actor+0x254)==-1800 && (readWord(0x106260)&255));
            if (phase==6) {
                assert(megamix::layers::cableFrame==int(tick) && anim()==0x3073 && !readWord(0x106260));
                float h=position(actor+0x258);
                assert(h<=last && h>=90);
                last=h;
                ++count;
                if (type==3 && tick==74) break;
            }
        }
        if (type==1) assert(phase==7 && count==168 && last==90);
        else assert(count==75);
        update(29);
        assert(megamix::layers::cableFrame<0);
    }
    set(0xa8958,0);
    set(0xa4038,megamix::roster::participant(megamix::Wrestler::LaParka));
    set(0xa10d4,0);
    set(0x84630,0x80092b5c);
    set(0xa9c70,11);
    set(0xa9c74,0x1234);
    update(3);
    update(4);
    update(5);
    assert(readWord(0x84630)==0x80091cc0+9*0xdc);
    assert(position(0xa9c74)==0 && position(0xa9c78)==-8 && position(0xa9c7c)==40);
    update(29);
    assert(readWord(0x84630)==0x80092b5c && readWord(0xa9c74)==0x1234);
    set(0xa9c70,0);

    // Walk all nine pages of additions to the ring. Count game ticks, even
    // with repeated presentation calls or the original pyro setting.
    useHavoc=true;
    for (unsigned slot=1;slot<std::size(megamix::roster::imports);++slot) {
        megamix::december=slot>=23;
        megamix::beach=slot>=17 && slot<23;
        megamix::january=slot>=9 && slot<17;
        useHavoc=slot<9;
        reactions.clear();
        set(0xa4038,megamix::roster::menuId(slot));
        set(0xa10d4,0);
        update(3);
        if (slot==2 && !megamix::pyro::stockOnly()) assert(!readWord(0x133c30));
        update(4);
        unsigned stage=0, steps=0, high=0,holdChanges=0,last=0;
        int snow=-1;
        for (unsigned i=0;i<2080 && !readWord(0xa10d4);i++) {
            update(5);
            if (phase==5) {
                ++stage;
                if (slot!=2) {
                    auto expected=tick>=48 && tick<192 ? tick-47 : 0;
                    assert(readWord(0x106260)==expected);
                    nm_walk_title(ram.data());
                    assert(readWord(0x106260)==expected);
                }
                if (slot==7 && tick==236) assert(megamix::media::themeLevel==36);
                if (anim()==0x6d15) {
                    unsigned k=readWord(actor+0x2f4)&0xffff;
                    assert(k<62);
                    if (k==31) ++high;
                    if (tick>=232 && tick<304 && !megamix::pyro::stockOnly()) {
                        assert(k>=32 && k<=44);
                        if (k!=last) ++holdChanges;
                        last=k;
                    }
                }
            }
            if (phase==6 && tick<432) {
                assert(anim()==(slot==21?0x306d:0x4468));
                assert(megamix::media::themeLevel==128);
                assert(position(actor+0x25c)==1646.f-3.f*tick);
                if (slot==13) {
                    assert(std::abs(position(0x104478))<180);
                    if (tick==431) assert(position(0x10447c)>470);
                }
                ++steps;
            }
            if (phase==7) {
                if (slot==13 && (tick==80 || tick==145)) {
                    constexpr unsigned head=0xa1130+5*0x7c;
                    set(head,std::bit_cast<unsigned>(282.f));
                    set(head+4,0); set(head+8,std::bit_cast<unsigned>(90.f));
                    nm_walk_gaze(ram.data(),1);
                    assert(position(head)==282.f);
                    nm_walk_gaze(ram.data(),0);
                    assert(position(head)==180.f && position(head+8)==180.f);
                    assert(tick==80 ? position(head+4)>50 : position(head+4)<0);
                }
                nm_walk_draw(ram.data());
                if (slot!=13) assert(reactions.size()==1+unsigned(tick>=(slot==2?25:10)));
            } else assert(reactions.size()<=1);
            const int now=nm_walk_snow_frame();
            if (slot==13 && (phase==6 || phase==7)) {
                assert(now>=snow);
                snow=now;
            } else assert(now<0);
        }
        const bool stock=megamix::pyro::stockOnly();
        if (slot==7) {
            assert(stage==262+(stock?0:60) && high==1 && (stock || holdChanges>=30));
            assert((reactions==std::vector<unsigned>{0x48,0x47}));
        }
        assert(steps==432 && phase==7);
        if (slot==13) {
            assert(snow>900);
            assert((reactions==std::vector<unsigned>{0x47,0x47,0x49,0x49,0x47}));
        } else if (slot!=7) assert(reactions.size()==2 && reactions.front()==reactions.back());
        assert(reactions.front()==(slot==8?0x4f:(slot==4 || slot==7)?0x48:0x47));
        update(29);
    }
    megamix::december=megamix::january=megamix::beach=false;
    useHavoc=false;
    if (!megamix::pyro::stockOnly()) {
        useHavoc=true;
        set(0xa4038,0xd34);
        set(0xa10d4,0);
        update(3);
        update(4);
        update(5);
        assert(megamix::layers::corridorFrame==0);
        update(29);
        assert(megamix::layers::corridorFrame<0 && !megamix::layers::entrance);
        update(3);
        update(4);
        for (unsigned t=0;t<megamix::layers::escortTicks;t++) {
            update(5);
            assert(megamix::layers::corridorFrame==int(t) && phase==5 && anim()==0x4468);
            assert(!readWord(0x106260));
            if (t) {
                const auto a=megamix::layers::hallway(t-1),b=megamix::layers::hallway(t);
                assert(std::abs(std::hypot(a.x-b.x,a.z-b.z)-4.f)<.03f);
                if (b.x<=-180) assert(b.z==megamix::layers::hallOrigin);
            }
            assert(nm_walk_diamond_frame(ram.data())<0 && !megamix::pyro::readCue().graveTick);
        }
        float prev=199, prevZ=146;
        for (unsigned t=0;t<200+238+147;++t) {
            update(5);
            assert(megamix::layers::corridorFrame<0);
            auto x=position(actor+0x254), z=position(actor+0x25c);
            assert(readWord(0x106260)==(t<144 ? t+1 : 0));
            assert(phase==5 && std::abs(x-prev)<5);
            if (z>=0) assert(x>=198);
            if (z<=-212) assert(x==0);
            if (t>0 && t<=200) {
                assert(std::abs(std::hypot(x-prev,z-prevZ)-4.44f)<.12f);
                if (prev-x>.3f) assert(readWord(actor+0x260)>2048);
            }
            prevZ=z;
            if (t>=200 && t<438) assert(anim()==0x2dde);
            if (t>=438) assert(anim()==0x6d14 && nm_walk_diamond_frame(ram.data())==int(t-200));
            assert(megamix::pyro::readCue().graveTick);
            prev=x;
        }
        update(5);
        assert(phase==6 && !megamix::pyro::readCue().graveTick);
        update(29);
        ddp=false;
        set(0xa4038,4);
        set(0xa10d4,0);
        update(3); update(4);
        set(actor+0x254,0);
        set(actor+0x25c,std::bit_cast<uint32_t>(-128.f));
        set(actor+0x260,2048);
        update(5);
        set(0x800,0);
        nm_walk_stage_root(ram.data(),actor+0x254,0xa113c,0x800);
        assert(position(0xa113c)==-199 && position(0xa1144)==114);
        assert(position(actor+0x25c)==-128);
        set(actor+0x25c,std::bit_cast<uint32_t>(-256.f));
        nm_walk_stage_root(ram.data(),actor+0x254,0xa113c,0x800);
        assert(position(0xa113c)<-100 && position(0xa1144)<0 && position(0x800)<0);
        assert(readWord(actor+0x254)==0 && readWord(actor+0x260)==2048);
        update(29);
        megamix::december=megamix::january=megamix::beach=false;
    useHavoc=false;
        ddp = useNitro = false;
        set(0xa4038, 4);
        set(0xa10d4, 0);
        set(0x133c30, 125);
        for (int i=0; i<=365; ++i) {
            megamix::media::audio=i;
            set(0x9ed18,i ? readWord(0x9ed18)+1 : 0);
            update(3);
            assert(!megamix::media::visible);
            if (i<360) assert(readWord(0x9ed18)<90);
            else assert(readWord(0x9ed18)==unsigned(i-270));
        }
        update(4);
        assert(readWord(0x9ed18)==210);
        update(29);
        useNitro=true;
    }

    // The opponent on Nitro also skips the video and uses the flat aisle.
    ddp = false;
    set(0xa4038, 4);
    set(0xa10d4, 0);
    set(0x133c30, 125);
    update(3);
    assert(readWord(0x133c30) == (megamix::pyro::extended() ? 170 : 125));
    set(0x9ed18, 0);
    update(4);
    assert(readWord(0x9ed18) == 210);
    set(0x9ed18, 286);
    update(5);
    assert(phase == 6 && !position(actor+0x258) && anim() == 0x4468);
    update(29);

    // A real Rock goes to the middle ropes, even outside RAW. No
    // imported action may leak into the opponent after a DDP entrance.
    useNitro=false;
    ram[0xbd5a0^3]=3;
    set(0xa4038,1);
    set(0x9ed18,286);
    bool planted=false;
    set(0x8400c+220*3,0x80361000);
    for (int i=0;i<960 && !readWord(0xa10d4);++i) {
        update(5);
        if (phase==7 && anim()==0x43cf) {
            const auto x=position(actor+0x254), z=position(actor+0x25c);
            assert(x>=149 && x<=170 && z>=155 && z<=205);
            if (tick>80 && tick<85) {
                assert(x==161 && z==178 && position(actor+0x258)==95);
                std::memset(ram.data()+0x361000,0,84*16);
                nm_walk_rope_built(ram.data(),3);
                assert((readWord(0x361000+(5*12+8)*16+4)>>16)==31);
                assert((readWord(0x360000+(12+8)*16+4)>>16)==27);
                assert(readWord(0x361000+8*16+4)==0);
                planted=true;
            }
        }
    }
    assert(phase==7 && anim()==0x43cf);
    assert(planted);
    assert(nm_walk_water_frame(ram.data())<0);
    update(29);
    assert((readWord(0x361000+(5*12+8)*16+4)>>16)==0);

    // A synthetic table with the correct size for the bottle animation.
    // Exercise both performers without requiring any commercial assets.
    constexpr unsigned item=0x16c31d8+4*(0x43b0-1);
    std::vector<uint8_t> image(item+8);
    constexpr unsigned length=4+119*98;
    image[item+6]=length>>8;
    image[item+7]=length&255;
    megamix::prepareEntranceActions(image);
    set(0xa4038,0x101);
    set(0xa10d4,0);
    set(0x106370,0xffffffff);
    constexpr auto manager=actor+0x318;
    set(manager+0x264,0x07020000);
    set(0x1066dc,8);
    set(0x9ed18,286);
    set(actor+0x2f4,0x44680000);
    unsigned applause=0, spray=0, mount=0;
    bool turned=false, passed=false;
    float lastX=0,lastZ=0;
    for (int i=0;i<1100 && !readWord(0xa10d4);++i) {
        update(5);
        const float x=position(actor+0x254), z=position(actor+0x25c);
        if (phase==6) {
            for (auto who : {actor,manager}) {
                const float lateral=position(who+0x254), depth=position(who+0x25c);
                if (depth>495) assert(lateral<90);
                if (depth>198 && depth<399) assert(lateral>400);
                assert(lateral>=0 && lateral<=433);
                assert(position(who+0x258)==0);
            }
            if (x>120 && x<300 && z==430) turned=true;
            if (x==432 && z<190) passed=true;
            if (i>1) {
                const float step=std::hypot(x-lastX,z-lastZ);
                assert(step>2.9f && step<=4.01f);
            }
            lastX=x; lastZ=z;
        }
        if (phase!=7) continue;
        const unsigned action=anim();
        assert(action==0x2e51 || action==0x2dde || action==0x6e00 || action==0x2e4f);
        if (anim()==0x2e51) ++mount;
        if (uint16_t(readWord(manager+0x2f0))==0x31d2) {
            assert(position(manager+0x258)==0 && position(manager+0x254)==432);
            assert(position(manager+0x25c)==119 && readWord(manager+0x260)==1024);
            assert(uint16_t(readWord(manager+0x2f4))==applause);
            ++applause;
        }
        const int frame=nm_walk_water_frame(ram.data());
        if (frame>=0) {
            assert(anim()==0x6e00 && frame==74+int(spray));
            if (frame==182) {
                const auto pitch=0xa1130+5*0x7c;
                set(pitch,std::bit_cast<uint32_t>(180.f));
                nm_walk_gaze(ram.data(),1);
                assert(position(pitch)==180);
                nm_walk_gaze(ram.data(),0);
                assert(position(pitch)==268);
            }
            ++spray;
        }
    }
    assert(turned && passed && mount==24 && applause==105 && spray==135);
    assert(readWord(0xa10d4)==2 && anim()==0x2e4f);
    update(29);
    // The pair remains available after both entrances stop. The header
    // and gameplay descriptor must agree, including the prone exit.
    for (unsigned side=0;side<2;++side) {
        const unsigned id=0x6e10+side;
        ctx.r5=id; ctx.r4=0x80100000;
        assert(nm_motion_resolve(ram.data(),&ctx) && ctx.r2==id);
        nm_motion_descriptor(ram.data(),&ctx);
        ctx.r4=id;
        assert(nm_motion_header(&ctx,0) && ctx.r2==(side?64:112));
        assert(ram[(0x100000+4)^3]==ctx.r2);
        assert(nm_motion_header(&ctx,2) && ctx.r2==(side?38:1));
        assert(ram[(0x100000+7)^3]==ctx.r2);
        assert(readWord(0x100000)==(side?2044:0));
        assert(ram[(0x100000+10)^3]==(side?40:0));
        ctx.r4=side;
        set(slot+0xc0*side+4,id<<16);
        assert(nm_motion_status(ram.data(),&ctx) && ctx.r2==(side?0:6));
    }
    assert(!nm_motion_private(0x6e0f) && !nm_motion_private(0x6e10+megamix::cutter::count));
}
