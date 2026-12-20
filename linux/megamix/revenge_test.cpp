// Standalone ROM-pair verification. Build separately, without registry.cpp.
#include "megamix/registry.h"
#include "megamix/revenge.h"
#include "megamix/revenge_files.h"
#include "megamix/revenge_moves.h"
#include <cstdio>
#include <cstring>
#include <fstream>

namespace {
using namespace megamix;
using namespace megamix::revenge;
using Data = std::vector<uint8_t>;
unsigned visible = 1;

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

void moves(Bytes rom, Data& ram) {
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

void graphics(Data& ram) {
    // Minimal live-node fixture. Dummy pointers and counts must be restored.
    constexpr unsigned nodes = 0x210000;
    auto put = [&](unsigned pos, uint32_t value) { std::memcpy(&ram[pos], &value, 4); };
    auto get = [&](unsigned pos) {
        uint32_t value;
        std::memcpy(&value, &ram[pos], 4);
        return value;
    };
    for (unsigned i = 1; i < 4 * 28; ++i) {
        const unsigned actor = 0x91cc0 + i*0xdc, node = nodes + i*0xb8;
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
        nm_ddp_draw_begin(ram.data(), parity);
        for (unsigned player = 0; player < 4; ++player) {
            const unsigned start = 0x79d000 + 0x600*(player*2+parity);
            const unsigned verts = (player == 3 ? 0x798800 : 0x7b0000 + 0x4800*player) + 0x2400*parity;
            for (unsigned part = 1; part < 28; ++part) {
                const auto dl = get(nodes + (player*28+part)*0xb8 + 52);
                if (!(mask & (1u<<player))) {
                    check(dl == 0x80000018, "Another player's material changed");
                    continue;
                }
                if (part > 20) { check(!dl, "Unexpected accessory"); continue; }
                const auto address = dl - 0x80000000;
                check(address >= start && address < start+0x600, "Script outside active parity");
                check(get(address) == 0xdc38000e && get(address+16) >> 24 == 1, "Invalid joint script");
                const auto vertex = get(address+20);
                check(vertex >= verts && vertex < verts+0x2400, "Vertex outside active parity");
            }
        }
        nm_ddp_draw_end(ram.data());
        check(std::equal(ram.begin(), ram.begin()+0x790000, before.begin()), "Guest nodes changed");
        check(std::equal(ram.begin()+0x7a0000, ram.begin()+0x7b0000, before.begin()+0x7a0000),
              "Arena memory changed");
        check(std::equal(ram.begin()+0x7c0000, ram.end(), before.begin()+0x7c0000),
              "High expansion memory changed");
      }
    }
}
}

namespace megamix {
bool isDdp(unsigned p) { return p == 0; }
bool drawDdp(unsigned p) { return (visible & (1u<<p)) != 0; }
}

int main(int argc, char** argv) try {
    check(argc == 3, "Expected canonical Revenge USA and No Mercy USA Rev 1 z64 paths");
    const auto donor = readImage(argv[1], 0x1000000);
    const auto nm = readImage(argv[2], 0x2000000);
    check(u32(nm, 0x3b) == 0x4e573445 && nm[0x3f] == 1, "Expected No Mercy USA Rev 1");
    check(!loadRevengeDdp(Bytes(donor).first(0x8000)), "Accepted truncated donor");
    check(loadRevengeDdp(donor), "Failed to load DDP");
    check(ddpMoveset().size() == 1526 && ddpParameters().size() == 64 &&
          ddpDamage().size() == 6696 && ddpMotion(0).empty(), "Invalid profile");
    Data ram(0x800000);
    moves(nm, ram);
    graphics(ram);
    std::puts("DDP tests passed");
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "DDP verification failed: %s\n", e.what());
    return 1;
}
