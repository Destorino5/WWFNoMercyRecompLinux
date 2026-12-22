#pragma once
#include <cstdint>
#include "alternates.h"
#include <filesystem>
#include <string_view>

namespace megamix {
enum class Wrestler : uint32_t {
    Rock = 1, Kane = 4, Tazz = 0x0303, DVon = 0x0503, BuhBuhRay = 0x0504, Ddp = 0x57520001,
    Piper, Goldberg, Hart, Benoit, Steiner, Finlay, Booker, Jericho98,
    Disco, Meng, Bulldog98, Neidhart, Glacier, Kanyon, Saturn98, Hammer,
    Nagata, Zbyszko, Barbarian, Wrath, LaParka, StevieRay,
    Eddy, Psychosis, Rey, Malenko, Juvi, Ultimo, Chavo, Wright,
    Hogan, Giant, Adams, Hall, Norton, Bagwell, Bischoff, ScottSteiner, Hennig,
    Nash, Sting, Luger, Savage, Konnan,
    Raven, Lodi, Riggs, SickBoy, Reese, Kidman,
    AkiMan, Shogun, Executioner, DrFrank, Jekel, Maya,
    HawkHana, KimChee, DakeKen, Brickowski, MingChee, HanZoMon
};
enum class Venue : uint32_t { Raw = 0, Nitro = 0x564e0001, Havoc = 0x564e0015, SouledOut = 0x564e0016, Bash = 0x564e0017, Starrcade = 0x564e0018, SuperBrawl = 0x564e0019 };
// US Rev 1 event numbers. Nitro shares a host event with RAW.
constexpr bool flatAisle(unsigned event, bool nitro) {
    return nitro || (event < 10 && event != 0 && event != 2); // RAW 462B, SmackDown 462D
}
struct Card {
    Wrestler first, second;
    Venue venue;
    unsigned firstType=0, secondType=0;
    constexpr bool needsDonor() const {
        return alternates::separate(unsigned(first)) || alternates::separate(unsigned(second)) ||
               first >= Wrestler::Ddp || second >= Wrestler::Ddp || venue != Venue::Raw;
    }
};
inline constexpr Card raw{Wrestler::Tazz, Wrestler::Kane, Venue::Raw};
inline constexpr Card nitro{Wrestler::Ddp, Wrestler::Kane, Venue::Nitro};
bool isDdp(unsigned playerZeroBased);
bool usesDdpMoves(unsigned playerZeroBased);
bool drawDdp(unsigned actorIndex);
unsigned ddpAttire(const uint8_t* ram, unsigned actorIndex);
unsigned importModel(const uint8_t* ram, unsigned actor);
unsigned importMoves(unsigned player);
bool isNitro();
bool isHavoc();
bool isSouledOut();
bool isBash();
bool isStarrcade();
bool isSuperBrawl();
bool choose(Card card, const std::filesystem::path& profile, const std::filesystem::path& donor = {});
bool importDonor(const std::filesystem::path& profile, const std::filesystem::path& path);
void openExhibition();
bool parse(std::string_view input, Card& out);
void finishEntrance();
}
