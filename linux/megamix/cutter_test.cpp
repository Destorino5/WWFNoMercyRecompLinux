// Link the patched US Rev 1 command and action readers themselves. The test
// runs without starting a renderer or a match. See docs/megamix-test-5.md.
#include "funcs.h"
#include "cutter.h"
#include "page_moves.h"
#include "revenge.h"
#include "walk.h"
#include <cassert>
#include <cstdlib>

// A private track must never call through to the cartridge DMA path.
void func_80034310(uint8_t*,recomp_context*) { std::abort(); }
void osCartRomInit_recomp(uint8_t*,recomp_context*) { std::abort(); }
void osEPiStartDma_recomp(uint8_t*,recomp_context*) { std::abort(); }
void osRecvMesg_recomp(uint8_t*,recomp_context*) { std::abort(); }
#include <fstream>
#include <iostream>

namespace megamix { unsigned pageSlot=0; unsigned importMoves(unsigned){return pageSlot;} bool usesDdpMoves(unsigned player) { return player==0 || player==3; } }

int main(int argc,char** argv) {
    assert(argc==2);
    std::vector<uint8_t> image(0x1000000),memory(0x800000);
    std::ifstream donor(argv[1],std::ios::binary);
    assert(donor.read(reinterpret_cast<char*>(image.data()),image.size()));
    assert(megamix::loadRevengeDdp(image));
    uint8_t* rdram=memory.data();
    using namespace megamix;
    unsigned delivered=0, keys=0;
    for (auto route:cutter::routes) for (unsigned slot=0;slot<4;++slot) {
        const auto& move=cutter::moves[route.pair];
        pageSlot=move.owner;
        const unsigned first=cutter::action+2*route.pair;
        const bool imported=usesDdpMoves(slot);
        recomp_context ctx{};
        const gpr actor=int32_t(0x80159990+slot*0x358);
        MEM_W(0x2e4,actor)=int32_t(0x80334000);
        MEM_H(0x8fa70+slot*0x448+route.command*2,0xffffffff80000000ull)=route.master;
        MEM_H(0x15a700+route.master*2,0xffffffff80000000ull)=route.native-0x3322;
        ctx.r29=int32_t(0x80333000);
        ctx.r4=actor;ctx.r5=slot;ctx.r6=route.command;
        func_800EC698(rdram,&ctx);
        assert(unsigned(MEM_H(0x30a,actor))==(imported?first:route.master));
        assert(unsigned(MEM_H(0x308,actor))==route.command);
        if (move.contact) {
            for (unsigned offset:{0u,3u,4u}) {
                ctx.r4=actor;ctx.r5=offset;
                func_80130878(rdram,&ctx);
                assert(ctx.r2==route.native+offset);
            }
        }
        for (unsigned side=0;side<(move.other.file?2u:1u);++side) {
            ctx.r4=actor;ctx.r5=side+move.contact;
            func_80130878(rdram,&ctx);
            unsigned id=ctx.r2;
            assert(id==(imported?first:route.native+move.contact)+side);
            if (!imported) continue;
            ++delivered;
            ctx.r4=id;
            func_80011A54(rdram,&ctx);
            const auto src=ddpMotion(cutter::source(id));
            assert(ctx.r2==revenge::u16(src,2));
            ctx.r4=int32_t(0x80330000);ctx.r5=id;
            func_80011BD8(rdram,&ctx);
            const auto& role=cutter::role(id);
            assert(MEM_BU(4,0xffffffff80330000ull)==role.ticks);
            assert(MEM_BU(7,0xffffffff80330000ull)==role.exit);
            assert(MEM_BU(10,0xffffffff80330000ull)==role.impact);
            assert(MEM_BU(20,0xffffffff80330000ull)==role.recovery);
            ctx.r4=id;
            func_80011D30(rdram,&ctx);
            assert(uint32_t(ctx.r2)==0x80000000+cutter::eventAddress(id));
            if (route.command==104 && move.owner==3) {
                assert(MEM_BU(0,ctx.r2)==(side?78:34));
            } else if (move.owner>=23) {
                assert(MEM_BU(0,ctx.r2)>0 && MEM_BU(0,ctx.r2)<=role.ticks);
            } else if (route.command==104) {
                assert(MEM_BU(0,ctx.r2)==(side?30:8));
                if (!side) assert(MEM_BU(2,ctx.r2)==25 && MEM_BU(4,ctx.r2)==83);
            }
            if (route.command==105 && !move.owner) assert(MEM_BU(0,ctx.r2)==(side?41:48));
            if (route.command==70) assert(MEM_BU(0,ctx.r2)==(side?40:8));
            for (unsigned i=0;i<14;i+=2) assert(MEM_BU(i,ctx.r2)<=role.ticks);
            // Pass every key through the real double-buffer reader. Neither
            // role may use another actor's queue or a guest cartridge offset.
            const unsigned actorSlot=(slot+side)%4;
            const gpr cache=0xffffffff80069f20ull+actorSlot*0xc0;
            for (unsigned j=0;j<2;++j) MEM_W(8+4*j,cache)=0x80300000+actorSlot*256+j*128;
            for (unsigned i=0;i<(src.size()-4)/98;++i) {
                ++keys;
                ctx.r4=actorSlot;ctx.r5=id;
                MEM_B(2,cache)=i%2;MEM_H(6,cache)=i*2;
                assert(nm_motion_frame(rdram,&ctx,!i));
                const gpr buffer=MEM_W(8+4*(i%2),cache);
                for (unsigned k=0;k<98;++k) assert(MEM_BU(k,buffer)==src[4+i*98+k]);
            }
        }
    }
    // Run every additional route through the real generated action selector
    // and both track lookups. Exercise each private pair's full key stream
    // once here, including the caller's side offset, with memory guards.
    unsigned extended=0, borrowed=0;
    std::array<bool,cutter::count> covered{};
    for (pageSlot=1;pageSlot<std::size(roster::imports);++pageSlot) {
        const auto bank=revenge::file(image,roster::imports[pageSlot].moves);
        for (const auto& row:revenge::pageRules) {
            const unsigned rule=row.master[pageSlot-1];
            const auto expected=cutter::extension(bank,row.field,rule);
            if (!expected) continue;
            ++extended;
            recomp_context ctx{};
            const gpr actor=int32_t(0x80159990);
            MEM_W(0x2e4,actor)=int32_t(0x80334000);
            MEM_H(0x8fa70+row.command*2,0xffffffff80000000ull)=rule;
            ctx.r29=int32_t(0x80333000);
            ctx.r4=actor;ctx.r5=0;ctx.r6=row.command;
            func_800EC698(rdram,&ctx);
            assert(unsigned(MEM_H(0x30a,actor))==expected);
            assert(nm_finisher_action(0x448,row.command,rule)==rule);
            assert(nm_finisher_action(0,row.command,0xffff)==0xffff);
            bool local=cutter::track(expected);
            if (!local) ++borrowed;
            const bool pair=local?bool(cutter::move(expected).other.file):
                bool(cutter::shared[expected-cutter::sharedAction].receiver);
            for (unsigned side=0;side<=unsigned(pair);++side) {
                ctx.r4=actor;ctx.r5=side;
                func_80130878(rdram,&ctx);
                const unsigned id=ctx.r2;
                if (!local) {
                    assert(id==cutter::shared[expected-cutter::sharedAction].native+side);
                    continue;
                }
                assert(id==expected+side && cutter::track(id));
                assert(cutter::source(id)==0x110bu+revenge::u16(bank,2*(row.field+side)));
                if (covered[cutter::index(id)]) continue;
                covered[cutter::index(id)]=true;
                const auto src=ddpMotion(cutter::source(id));
                ctx.r4=int32_t(0x80330000);ctx.r5=id;
                func_80011BD8(rdram,&ctx);
                const auto& role=cutter::role(id);
                assert(MEM_BU(4,0xffffffff80330000ull)==role.ticks);
                assert(MEM_BU(7,0xffffffff80330000ull)==role.exit);
                assert(MEM_BU(20,0xffffffff80330000ull)==role.recovery);
                ctx.r4=id;
                func_80011D30(rdram,&ctx);
                assert(uint32_t(ctx.r2)==0x80000000+cutter::eventAddress(id));
                for (unsigned i=0;i<14;i+=2) assert(MEM_BU(i,ctx.r2)<=role.ticks);
                const gpr cache=0xffffffff80069f20ull+side*0xc0;
                for (unsigned j=0;j<2;++j) MEM_W(8+4*j,cache)=0x80300000+side*256+j*128;
                for (unsigned i=0;i<(src.size()-4)/98;++i) {
                    ++keys;
                    ctx.r4=side;ctx.r5=id;
                    MEM_B(2,cache)=i%2;MEM_H(6,cache)=i*2;
                    assert(nm_motion_frame(rdram,&ctx,!i));
                    const gpr buffer=MEM_W(8+4*(i%2),cache);
                    for (unsigned k=0;k<98;++k) assert(MEM_BU(k,buffer)==src[4+i*98+k]);
                }
            }
        }
    }
    // Run every rear corner and generated counter through the patched
    // actor and track readers. Test both roles. A fallback attack may
    // never be paired with the donor's unrelated counter.
    pageSlot=unsigned(Wrestler::Konnan)-unsigned(Wrestler::Ddp);
    constexpr unsigned directions[]{0x1054,0x1056,0x1054,0x1056,0x105e,
                                    0x1060,0x105e,0x1060,0x1068,0x1072};
    constexpr unsigned clips[]{0x3d5a,0x3d54,0x3d5a,0x3d54,0x3d52,
                               0x3d58,0x3d52,0x3d58,0x3d56,0x3d66};
    for (unsigned i=0;i<10;i++) {
        auto rule=directions[i], command=130+i;
        for (const auto& row:revenge::pageRules)
            if (row.command==command) assert(row.master[pageSlot-1]==rule);
        recomp_context ctx{};
        const gpr actor=int32_t(0x80159990);
        MEM_W(0x2e4,actor)=int32_t(0x80334000);
        MEM_H(0x8fa70+command*2,0xffffffff80000000ull)=rule;
        MEM_H(0x15a700+rule*2,0xffffffff80000000ull)=clips[i]-0x3322;
        ctx.r29=int32_t(0x80333000);
        ctx.r4=actor; ctx.r5=0; ctx.r6=command;
        func_800EC698(rdram,&ctx);
        assert(unsigned(MEM_H(0x30a,actor))==rule);
        for (unsigned side:{0u,1u}) {
            ctx.r4=actor; ctx.r5=side;
            func_80130878(rdram,&ctx);
            assert(ctx.r2==clips[i]+side);
        }
    }
    assert(extended==824 && borrowed==141);
    std::cout<<extended<<" extended assignments including "<<borrowed<<" shared clips passed\n";
    std::cout<<std::size(cutter::routes)<<" command paths, "<<delivered
             <<" resolved tracks, "<<keys<<" key reads and stock isolation passed\n";
}
