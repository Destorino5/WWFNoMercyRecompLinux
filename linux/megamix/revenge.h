#pragma once
#include <cstdint>
#include <span>

namespace megamix {
// Import once on the startup thread, before starting the game or its workers.
// DDP owns his own source assets. Nothing is written to the No Mercy cartridge.
bool backstageReady();
bool loadBackstage(std::span<const uint8_t> rom);
bool loadRevengeDdp(std::span<const uint8_t> rom);
std::span<const uint8_t> ddpMotion(unsigned sourceFile);
std::span<const uint8_t> ddpMoveset();
std::span<const uint8_t> ddpDamage();
std::span<const uint8_t> ddpParameters();
}
extern "C" int nm_ddp_joint_needed(uint32_t actor);
extern "C" void nm_ddp_draw_begin(uint8_t* ram, uint32_t parity);
extern "C" void nm_ddp_draw_end(uint8_t* ram);
extern "C" uint32_t nm_ddp_move(const uint8_t* ram, uint32_t player, uint32_t command, uint32_t original);
extern "C" void nm_ddp_check_moves(const uint8_t* ram, uint32_t player);
extern "C" uint32_t nm_finisher_action(unsigned tableOffset, unsigned command, unsigned original);
extern "C" uint32_t nm_finisher_track(unsigned action, unsigned side);
extern "C" uint32_t nm_finisher_events(uint8_t* r, unsigned id);
