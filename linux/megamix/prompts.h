#pragma once
#include <filesystem>
#include <string>
#include <cstdint>

namespace megamix::prompts {
void init(const std::filesystem::path& profile);
std::string button(unsigned slot);
std::string cycle(unsigned slot);
void refresh();
void selected(int joystick);
}
extern "C" uint32_t nm_prompt(uint8_t* r, unsigned glyph);
extern "C" void nm_prompt_sprite(uint8_t* ram,unsigned file,uint32_t texture,unsigned size);
extern "C" void nm_prompt_arena(uint8_t* ram, uint32_t texture);
