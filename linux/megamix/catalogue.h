#pragma once
#include "registry.h"
#include "alternates.h"
#include <algorithm>
#include <array>
#include <string>

namespace megamix::catalogue {
// US Rev 1 identity table, 80047124. Each bit selects one of the four
// attires. A named alternate has its own key even when the engine ID is shared.
// Slugs are stable within an edition and never depend on the sort order.
enum class Affiliation { Wcw, Nwo, Wolfpac };
struct Entry {
    unsigned id, attire;
    const char *name, *slug, *aliases;
    bool wcw = false;
    Affiliation affiliation=Affiliation::Wcw;
    std::string key() const { return (wcw ? "wcw-1998/" : "wwf-2000/") + std::string(slug); }
    std::string label() const { return std::string(name) + (wcw ? " (WCW 1998)" : " (WWF 2000)"); }
};
// Media-only rows have no roster ID or attire and cannot enter a match.
inline constexpr Entry entries[]{
    {0,0,"nWo White","nwo-white","nwo hollywood|nwo black and white",true,Affiliation::Nwo},
    {0,0,"nWo Red","nwo-red","nwo wolfpac|wolfpac|wolfpack",true,Affiliation::Wolfpac},
    {0x0001, 0x0f, "The Rock", "rock", "rock|dwayne johnson"},
    {0x0002, 0x0f, "Steve Austin", "steve-austin", "austin|stone cold|stone cold steve austin|scsa"},
    {0x0003, 0x0f, "Undertaker", "undertaker", "the undertaker|taker"},
    {0x0004, 0x0f, "Kane", "kane", ""},
    {0x0005, 0x0f, "Steven Richards", "steven-richards", "stevie richards"},
    {0x0006, 0x0f, "Mankind", "mankind", ""},
    {0x0007, 0x0f, "Cactus Jack", "cactus-jack", ""},
    {0x0008, 0x0f, "Mick Foley", "mick-foley", "foley"},
    {0x0009, 0x0f, "Shawn Michaels", "shawn-michaels", "hbk"},
    {0x0101, 0x0f, "Triple H", "triple-h", "hhh|hunter hearst helmsley"},
    {0x0102, 0x0f, "X-Pac", "x-pac", "xpac"},
    {0x0103, 0x0f, "Mr. Ass", "mr-ass", "billy gunn|mr ass"},
    {0x0104, 0x0f, "Road Dogg", "road-dogg", "road dogg jesse james"},
    {0x0201, 0x0f, "Chris Benoit", "chris-benoit", "benoit"},
    {0x0202, 0x0f, "Dean Malenko", "dean-malenko", "malenko"},
    {0x0203, 0x0f, "Perry Saturn", "perry-saturn", "saturn"},
    {0x0204, 0x0f, "Eddie Guerrero", "eddie-guerrero", "guerrero"},
    {0x0301, 0x0f, "Chris Jericho", "chris-jericho", "jericho|y2j"},
    {0x0302, 0x0f, "Kurt Angle", "kurt-angle", "angle"},
    {0x0303, 0x0f, "Tazz", "tazz", "taz"},
    {0x0304, 0x0f, "Test", "test", ""},
    {0x0305, 0x05, "Godfather", "godfather", "the godfather"},
    {0x0305, 0x0a, "The Goodfather", "the-goodfather", ""},
    {0x0306, 0x0f, "D'Lo Brown", "d-lo-brown", "dlo brown|dlo"},
    {0x0307, 0x0f, "Val Venis", "val-venis", "venis"},
    {0x0308, 0x0f, "Ken Shamrock", "ken-shamrock", "shamrock"},
    {0x0401, 0x0f, "Rikishi", "rikishi", ""},
    {0x0402, 0x0f, "Grand Master Sexay", "grand-master-sexay", "grandmaster sexay"},
    {0x0403, 0x0f, "Scotty Too Hotty", "scotty-too-hotty", "scotty 2 hotty"},
    {0x0404, 0x0f, "Edge", "edge", ""},
    {0x0405, 0x0f, "Christian", "christian", ""},
    {0x0406, 0x0f, "Matt Hardy", "matt-hardy", "matt"},
    {0x0407, 0x0f, "Jeff Hardy", "jeff-hardy", "jeff"},
    {0x0501, 0x0f, "Faarooq", "faarooq", "farooq"},
    {0x0502, 0x0f, "Bradshaw", "bradshaw", "jbl"},
    {0x0503, 0x0f, "D-Von Dudley", "d-von-dudley", "dvon dudley|d von"},
    {0x0504, 0x0f, "Buh Buh Ray Dudley", "buh-buh-ray-dudley", "bubba ray dudley|bubba ray"},
    {0x0505, 0x0f, "Hardcore Holly", "hardcore-holly", "bob holly"},
    {0x0506, 0x0f, "Crash", "crash", "crash holly"},
    {0x0507, 0x0f, "Big Boss Man", "big-boss-man", "boss man|bossman"},
    {0x0508, 0x0f, "Albert", "albert", ""},
    {0x0601, 0x0f, "Al Snow", "al-snow", ""},
    {0x0602, 0x0f, "Steve Blackman", "steve-blackman", "blackman"},
    {0x0603, 0x0f, "British Bulldog", "british-bulldog", "davey boy smith|bulldog"},
    {0x0604, 0x0f, "Mark Henry", "mark-henry", "henry"},
    {0x0605, 0x0f, "Viscera", "viscera", ""},
    {0x0606, 0x0f, "Andre The Giant", "andre-the-giant", ""},
    {0x0607, 0x0f, "Bull Buchanan", "bull-buchanan", "bull"},
    {0x0608, 0x0f, "Essa Rios", "essa-rios", "essa"},
    {0x0609, 0x05, "Taka Michinoku", "taka-michinoku", "taka"},
    {0x0609, 0x0a, "Funaki", "funaki", ""},
    {0x0701, 0x0f, "Chyna", "chyna", ""},
    {0x0702, 0x0f, "Stephanie McMahon", "stephanie-mcmahon", "stephanie"},
    {0x0703, 0x0f, "Tori", "tori", ""},
    {0x0704, 0x05, "Terri", "terri", ""},
    {0x0704, 0x0a, "Debra", "debra", ""},
    {0x0705, 0x0f, "Trish Stratus", "trish-stratus", "trish"},
    {0x0706, 0x0f, "Lita", "lita", ""},
    {0x0801, 0x05, "Ivory", "ivory", ""},
    {0x0801, 0x0a, "Jacqueline", "jacqueline", ""},
    {0x0802, 0x0f, "Linda McMahon", "linda-mcmahon", "linda"},
    {0x0803, 0x0f, "The Kat", "the-kat", ""},
    {0x0804, 0x05, "Mae Young", "mae-young", ""},
    {0x0804, 0x0a, "Fabulous Moolah", "fabulous-moolah", ""},
    {0x0805, 0x0f, "Ho", "ho", ""},
    {0x0901, 0x0f, "Vince McMahon", "vince-mcmahon", "vince|mr mcmahon"},
    {0x0902, 0x0f, "Shane McMahon", "shane-mcmahon", "shane"},
    {0x0903, 0x01, "Earl Hebner", "earl-hebner", "hebner"},
    {0x0903, 0x02, "Howard Finkel", "howard-finkel", ""},
    {0x0903, 0x04, "Paul Bearer", "paul-bearer", ""},
    {0x0903, 0x08, "Michael Cole", "michael-cole", ""},
    {0x0904, 0x01, "Jim Ross", "jim-ross", "jr"},
    {0x0904, 0x02, "Jerry Lawler", "jerry-lawler", ""},
    {0x0904, 0x04, "Pat Patterson", "pat-patterson", ""},
    {0x0904, 0x08, "Gerald Brisco", "gerald-brisco", ""},
    {unsigned(Wrestler::Ddp), 15, "Diamond Dallas Page", "ddp", "ddp|d d p", true},
    {unsigned(Wrestler::Piper), 15, "Roddy Piper", "roddy-piper", "piper|hot rod|rowdy roddy piper", true},
    {unsigned(Wrestler::Goldberg), 15, "Goldberg", "goldberg", "bill goldberg", true},
    {unsigned(Wrestler::Hart), 15, "Bret Hart", "bret-hart", "hitman|bret hitman hart", true},
    {unsigned(Wrestler::Benoit), 15, "Chris Benoit", "benoit", "benoit|crippler", true},
    {unsigned(Wrestler::Steiner), 15, "Rick Steiner", "rick-steiner", "dog faced gremlin", true},
    {unsigned(Wrestler::Finlay), 15, "Fit Finlay", "fit-finlay", "fit finley|finlay|finley", true},
    {unsigned(Wrestler::Booker), 15, "Booker T", "booker-t", "booker", true},
    {unsigned(Wrestler::Jericho98), 15, "Chris Jericho", "jericho", "jericho|lionheart|lion heart", true},
    {unsigned(Wrestler::Disco), 15, "Disco Inferno", "disco-inferno", "disco", true},
    {unsigned(Wrestler::Meng), 15, "Meng", "meng", "haku", true},
    {unsigned(Wrestler::Bulldog98), 15, "British Bulldog", "bulldog", "davey boy smith|bulldog", true},
    {unsigned(Wrestler::Neidhart), 15, "Jim Neidhart", "jim-neidhart", "neidhart|anvil|jim the anvil neidhart", true},
    {unsigned(Wrestler::Glacier), 15, "Glacier", "glacier", "", true},
    {unsigned(Wrestler::Kanyon), 5, "Kanyon", "kanyon", "chris kanyon", true},
    {unsigned(Wrestler::Kanyon), 10, "Mortis", "mortis", "", true},
    {unsigned(Wrestler::Saturn98), 15, "Saturn", "saturn", "perry saturn", true},
    {unsigned(Wrestler::Hammer), 15, "Van Hammer", "van-hammer", "hammer", true},
    {unsigned(Wrestler::Nagata), 15, "Yuji Nagata", "yuji-nagata", "nagata|yugi nagata", true},
    {unsigned(Wrestler::Zbyszko), 15, "Larry Zbyszko", "larry-zbyszko", "zbyszko|larry zbysko", true},
    {unsigned(Wrestler::Barbarian), 15, "The Barbarian", "barbarian", "barbarian", true},
    {unsigned(Wrestler::Wrath), 15, "Wrath", "wrath", "", true},
    {unsigned(Wrestler::LaParka), 15, "La Parka", "la-parka", "laparka", true},
    {unsigned(Wrestler::StevieRay), 15, "Stevie Ray", "stevie-ray", "stevie", true},
    {unsigned(Wrestler::Eddy), 15, "Eddy Guerrero", "eddy-guerrero", "eddie guerrero|latino heat", true},
    {unsigned(Wrestler::Psychosis), 15, "Psychosis", "psychosis", "psicosis", true},
    {unsigned(Wrestler::Rey), 15, "Rey Mysterio Jr.", "rey-mysterio", "rey mysterio|rey misterio jr|rey misterio", true},
    {unsigned(Wrestler::Malenko), 15, "Dean Malenko", "dean-malenko-98", "malenko", true},
    {unsigned(Wrestler::Juvi), 15, "Juventud Guerrera", "juventud-guerrera", "juvi|juventud", true},
    {unsigned(Wrestler::Ultimo), 15, "Ultimo Dragon", "ultimo-dragon", "ultimo|ultimate dragon", true},
    {unsigned(Wrestler::Chavo), 15, "Chavo Guerrero Jr.", "chavo-guerrero", "chavo guerrero|chavo", true},
    {unsigned(Wrestler::Wright), 15, "Alex Wright", "alex-wright", "das wunderkind|alex wright", true},
    {unsigned(Wrestler::Hogan), 15, "Hollywood Hogan", "hollywood-hogan", "hogan|hulk hogan", true, Affiliation::Nwo},
    {unsigned(Wrestler::Giant), 15, "The Giant", "the-giant", "giant", true, Affiliation::Nwo},
    {unsigned(Wrestler::Adams), 15, "Brian Adams", "brian-adams", "brian adams", true, Affiliation::Nwo},
    {unsigned(Wrestler::Hall), 15, "Scott Hall", "scott-hall", "hall|razor ramon", true, Affiliation::Nwo},
    {unsigned(Wrestler::Norton), 15, "Scott Norton", "scott-norton", "norton", true, Affiliation::Nwo},
    {unsigned(Wrestler::Bagwell), 15, "Buff Bagwell", "buff-bagwell", "buff|bagwell", true, Affiliation::Nwo},
    {unsigned(Wrestler::Bischoff), 15, "Eric Bischoff", "eric-bischoff", "bischoff", true, Affiliation::Nwo},
    {unsigned(Wrestler::ScottSteiner), 15, "Scott Steiner", "scott-steiner", "big poppa pump", true, Affiliation::Nwo},
    {unsigned(Wrestler::Hennig), 15, "Curt Hennig", "curt-hennig", "hennig|mr perfect", true, Affiliation::Nwo},
    {unsigned(Wrestler::Nash), 15, "Kevin Nash", "kevin-nash", "nash|diesel", true, Affiliation::Wolfpac},
    {unsigned(Wrestler::Sting), 15, "Sting", "sting", "sting|crow sting", true, Affiliation::Wolfpac},
    {unsigned(Wrestler::Luger), 15, "Lex Luger", "lex-luger", "luger", true, Affiliation::Wolfpac},
    {unsigned(Wrestler::Savage), 15, "Macho Man", "macho-man", "randy savage|macho man randy savage", true, Affiliation::Wolfpac},
    {unsigned(Wrestler::Konnan), 15, "Konnan", "konnan", "k dawg", true, Affiliation::Wolfpac},
    {unsigned(Wrestler::Raven), 15, "Raven", "raven", "", true},
    {unsigned(Wrestler::Lodi), 15, "Lodi", "lodi", "", true},
    {unsigned(Wrestler::Riggs), 15, "Riggs", "riggs", "scotty riggs", true},
    {unsigned(Wrestler::SickBoy), 15, "Sick Boy", "sick-boy", "", true},
    {unsigned(Wrestler::Reese), 15, "Reese", "reese", "", true},
    {unsigned(Wrestler::Kidman), 15, "Kidman", "kidman", "billy kidman", true},
    {unsigned(Wrestler::AkiMan), 15, "AKI Man", "aki-man", "akiman", true},
    {unsigned(Wrestler::Shogun), 15, "Shogun", "shogun", "", true},
    {unsigned(Wrestler::Executioner), 15, "Executioner", "executioner", "", true},
    {unsigned(Wrestler::DrFrank), 15, "Dr. Frank", "dr-frank", "", true},
    {unsigned(Wrestler::Jekel), 15, "Jekel", "jekel", "jekyll", true},
    {unsigned(Wrestler::Maya), 15, "Maya Inca Boy", "maya-inca-boy", "mib", true},
    {unsigned(Wrestler::HawkHana), 15, "Hawk Hana", "hawk-hana", "", true},
    {unsigned(Wrestler::KimChee), 15, "Kim Chee", "kim-chee", "", true},
    {unsigned(Wrestler::DakeKen), 15, "Dake Ken", "dake-ken", "", true},
    {unsigned(Wrestler::Brickowski), 15, "Brickowski", "brickowski", "", true},
    {unsigned(Wrestler::MingChee), 15, "Ming Chee", "ming-chee", "", true},
    {unsigned(Wrestler::HanZoMon), 15, "Han Zo Mon", "han-zo-mon", "hanzomon", true}
};
inline const Entry* group(const Entry& w) {
    if (!w.id || w.affiliation==Affiliation::Wcw) return nullptr;
    for (auto& g:entries) if (!g.id && g.affiliation==w.affiliation) return &g;
    return nullptr;
}
inline const Entry* lookup(unsigned id, unsigned attire) {
    if (alternates::separate(id)) {
        const auto& person=alternates::people[id-alternates::first];
        id=person.parent;
        attire=person.sourceType(attire);
    }
    for (auto& w : entries) if (w.id == id && (w.attire & (1u << (attire & 3)))) return &w;
    return nullptr;
}
}
