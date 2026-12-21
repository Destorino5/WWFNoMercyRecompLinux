// Link the patched US Rev 1 command and action readers themselves. The test
// runs without starting a renderer or a match. See docs/megamix-test-5.md.
#include "funcs.h"
#include "cutter.h"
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

namespace megamix { bool usesDdpMoves(unsigned player) { return player==0 || player==3; } }

int main(int argc,char** argv) {
    assert(argc==2);
    std::vector<uint8_t> image(0x1000000),memory(0x800000);
    std::ifstream donor(argv[1],std::ios::binary);
    assert(donor.read(reinterpret_cast<char*>(image.data()),image.size()));
    assert(megamix::loadRevengeDdp(image));
    uint8_t* rdram=memory.data();
    using namespace megamix;
    for (unsigned slot=0;slot<4;++slot) for (unsigned command:{70u,72u,94u}) {
        const bool imported=usesDdpMoves(slot) && command!=94;
        recomp_context ctx{};
        const gpr actor=int32_t(0x80159990+slot*0x358);
        MEM_W(0x2e4,actor)=int32_t(0x80334000);
        MEM_H(0x8fa70+slot*0x448+command*2,0xffffffff80000000ull)=cutter::category;
        MEM_H(0x15a700+cutter::category*2,0xffffffff80000000ull)=0x37d6-0x3322;
        ctx.r29=int32_t(0x80333000);
        ctx.r4=actor;ctx.r5=slot;ctx.r6=command;
        func_800EC698(rdram,&ctx);
        assert(unsigned(MEM_H(0x30a,actor))==(imported?cutter::action:cutter::category));
        for (unsigned side:{0u,1u}) {
            ctx.r4=actor;ctx.r5=side;
            func_80130878(rdram,&ctx);
            unsigned id=ctx.r2;
            assert(id==(imported?cutter::action:0x37d6)+side);
            if (!imported) continue;
            ctx.r4=id;
            func_80011A54(rdram,&ctx);
            const auto src=ddpMotion(cutter::source(id));
            assert(ctx.r2==revenge::u16(src,2));
            ctx.r4=int32_t(0x80330000);ctx.r5=id;
            func_80011BD8(rdram,&ctx);
            assert(MEM_BU(4,0xffffffff80330000ull)==(side?64:112));
            assert(MEM_BU(7,0xffffffff80330000ull)==(side?38:1));
            ctx.r4=id;
            func_80011D30(rdram,&ctx);
            assert(uint32_t(ctx.r2)==0x807d0000+side*16);
            assert(MEM_BU(0,ctx.r2)==(side?40:8));
            // Pass every key through the real double-buffer reader. Neither
            // role may use another actor's queue or a guest cartridge offset.
            const unsigned actorSlot=(slot+side)%4;
            const gpr cache=0xffffffff80069f20ull+actorSlot*0xc0;
            for (unsigned j=0;j<2;++j) MEM_W(8+4*j,cache)=0x80300000+actorSlot*256+j*128;
            for (unsigned i=0;i<(src.size()-4)/98;++i) {
                ctx.r4=actorSlot;ctx.r5=id;
                MEM_B(2,cache)=i%2;MEM_H(6,cache)=i*2;
                assert(nm_motion_frame(rdram,&ctx,!i));
                const gpr buffer=MEM_W(8+4*(i%2),cache);
                for (unsigned k=0;k<98;++k) assert(MEM_BU(k,buffer)==src[4+i*98+k]);
            }
        }
    }
    std::cout<<"Native dispatch, both roles, 90 pose keys and stock isolation passed\n";
}
