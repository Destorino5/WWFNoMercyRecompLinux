#pragma once
#include <cstdint>
#include <filesystem>
#include <string_view>

namespace megamix {
enum class Wrestler : uint32_t { Kane = 4, Tazz = 0x0303, Ddp = 0x57520001 };
enum class Venue : uint32_t { Raw = 0, Nitro = 0x564e0001 };
struct Card {
    Wrestler first, second;
    Venue venue;
    constexpr bool needsDonor() const {
        return first == Wrestler::Ddp || second == Wrestler::Ddp || venue == Venue::Nitro;
    }
};
inline constexpr Card raw{Wrestler::Tazz, Wrestler::Kane, Venue::Raw};
inline constexpr Card nitro{Wrestler::Ddp, Wrestler::Kane, Venue::Nitro};
bool isDdp(unsigned playerZeroBased);
bool drawDdp(unsigned actorIndex);
bool isNitro();
bool choose(Card card, const std::filesystem::path& profile, const std::filesystem::path& donor = {});
bool importDonor(const std::filesystem::path& profile, const std::filesystem::path& path);
bool parse(std::string_view input, Card& out);
void finishEntrance();
}

extern "C" void nm_megamix_entrance(uint8_t* rdram, unsigned playerZeroBased,
    unsigned wrestlerID, unsigned phase, unsigned tickInPhase, unsigned venue);
