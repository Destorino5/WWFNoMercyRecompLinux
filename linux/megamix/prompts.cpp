#include "prompts.h"
#include "prompt_art.h"
#include "recompinput/players.h"
#include "recompinput/profiles.h"
#include <fstream>
#include <mutex>
#include <cstdio>

namespace megamix::prompts {
namespace {
std::filesystem::path config;
std::mutex lock;
std::array<Family,4> choices{};
struct Pad {
    int instance=-1;
    std::array<Key,16> keys{};
};
std::array<Pad,4> pads{};
int active=-1;
std::string caption(unsigned slot) {
    constexpr const char* names[]={"Auto","Steam","Xbox","N64"};
    return std::string("Prompts  ")+names[unsigned(choices.at(slot))];
}
}
void init(const std::filesystem::path& profile) {
    config=profile/"button-prompts.cfg";
    std::ifstream in(config);
    for (auto& option:choices) {
        unsigned value;
        if (in>>value && value<=unsigned(Family::Original)) option=Family(value);
    }
}
std::string button(unsigned slot) {
    std::lock_guard guard(lock);
    return caption(slot);
}
std::string cycle(unsigned slot) {
    std::lock_guard guard(lock);
    auto next=choices;
    next.at(slot)=Family((unsigned(next.at(slot))+1)%4);
    const auto temp=config.string()+".tmp";
    std::ofstream out(temp);
    for (auto value:next) out<<unsigned(value)<<'\n';
    out.close();
    std::error_code error;
    if (out) std::filesystem::rename(temp,config,error);
    if (!out || error) return "Cannot save prompts";
    choices=next;
    return caption(slot);
}
void selected(int joystick) {
    std::lock_guard guard(lock);
    active=joystick;
}

// Snapshot after SDL has processed attachment, removal and assignment.
// Neither the text renderer nor the game thread keeps an SDL handle.
void refresh() {
    std::array<Family,4> options;
    { std::lock_guard guard(lock); options=choices; }
    std::array<Pad,4> state{};
    for (unsigned p=0;p<4 && p<players::get_max_number_of_players();++p) {
        auto* pad=players::get_player(p).controller;
        if (!pad || !SDL_GameControllerGetAttached(pad)) continue;
        int profile=profiles::get_input_profile_for_player(p,InputDevice::Controller);
        if (profile<0) continue;
        auto& row=state[p];
        row.instance=SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad));
        auto name=SDL_GameControllerName(pad);
        auto family=identify(options[p],SDL_GameControllerGetVendor(pad),name?name:"",
                             SDL_GameControllerGetType(pad));
        if (family==Family::Original) continue;
        auto first=[&](GameInput input) {
            for (size_t i=0;i<num_bindings_per_input;++i) {
                auto field=profiles::get_input_binding(profile,input,i);
                if (!field.is_empty()) return field;
            }
            return InputField{};
        };
        for (unsigned g=0;g<row.keys.size();++g)
            if (binding[g]!=GameInput::COUNT) row.keys[g]=key(family,first(binding[g]));
        // A generic stick icon is meaningful only for a coherent set of axes.
        auto stick=[&](int axis) {
            for (auto [input,id] : {std::pair{GameInput::X_AXIS_NEG,-axis},
                {GameInput::X_AXIS_POS,axis},{GameInput::Y_AXIS_POS,-axis-1},{GameInput::Y_AXIS_NEG,axis+1}})
                if (first(input)!=InputField{InputType::ControllerAnalog,id}) return false;
            return true;
        };
        if (stick(3)) row.keys[5]={"RS",14,true};
        else if (stick(1)) row.keys[5]={"LS",14,true};
    }
    std::lock_guard guard(lock);
    pads=state;
}
Key current(unsigned glyph) {
    std::lock_guard guard(lock);
    const Pad* first=nullptr;
    for (const auto& pad:pads) if (pad.instance>=0) {
        if (pad.instance==active) return pad.keys[glyph];
        if (!first) first=&pad;
    }
    return first ? first->keys[glyph] : Key{};
}
}

// 80008D6C copies the packed tile immediately into the game's own string.
// The source atlas and any motifs sharing a texture remain intact.
extern "C" uint32_t nm_prompt(uint8_t* r,unsigned glyph) {
    using namespace megamix::prompts;
    if (glyph>=std::size(binding)) return 0;
    const auto k=current(glyph);
    if (k.label.empty()) return 0;
    const auto image=raster(k);
    constexpr unsigned tile=0x7d0100;
    for (unsigned i=0;i<image.size();++i) r[(tile+i)^3]=image[i];
    return 0x80000000u+tile;
}

// Stable navigation and some controller diagrams draw standalone sprites.
// Letter only the decoded button face. Keep the original size, UVs, alpha,
// bevel and palette. Each menu load starts from pristine cartridge data.
extern "C" void nm_prompt_sprite(uint8_t* r,unsigned file,uint32_t texture,unsigned size) {
    using namespace megamix::prompts;
    unsigned glyph;
    switch (file) {
        case 0x49e4: glyph=0; break;
        case 0x49e6: glyph=1; break;
        case 0x45ad: case 0x49ec: glyph=2; break;
        case 0x45ac: case 0x49ee: glyph=3; break;
        case 0x49f4: glyph=4; break;
        case 0x49f0: glyph=14; break;
        default: return;
    }
    const auto k=current(glyph);
    if (k.label.empty()) return;
    const unsigned src=texture-0x80000000u;
    const int width=glyph==14 ? 48 : 16;
    const bool tab=file==0x45ad || file==0x45ac;
    const unsigned header=tab ? 48 : 8;
    if (size!=header+width*8 || src<0x400 || src>0x800000-size || (src&3)) return;
    if (tab) {
        if (r[src^3]!='T' || r[(src+1)^3]!='E' || r[(src+2)^3]!='X' ||
            r[(src+5)^3]!=16 || r[(src+7)^3]!=16 || r[(src+8)^3]!=4) return;
    } else if (r[src^3]!=width-1 || r[(src+1)^3]!=15 || r[(src+3)^3]!=32) return;
    auto pixel=[&](int x,int y,int color) {
        uint8_t& pair=r[(src+header+(width*y+x)/2)^3];
        const unsigned shift=(x&1)?0:4;
        const int old=(pair>>shift)&15;
        if (old) pair=(pair&~(15<<shift)) | (color<<shift);
    };
    const bool arrow=glyph==2 || glyph==3;
    const int center=glyph==2 ? 9 : glyph==3 ? 7 : width/2;
    const int left=center-(k.label.size()==2?5:2);
    for (int y=arrow?4:3;y<=(arrow?11:12);++y) {
        const int fill=arrow ? 8-(y-4)/2 : glyph==0 ? 15 : glyph==1 ? 10 : 3;
        const int half=arrow ? 5 : glyph==14 ? 15 : 6;
        for (int x=center-half;x<=center+half;++x) pixel(x,y,fill);
    }
    int pos=left;
    for (char c:k.label) {
        auto rows=letter(c);
        for (int y=0;y<7;++y) for (int x=0;x<5;++x) {
            if (rows[y]&(16>>x)) {
                if (arrow) pixel(pos+x,y+5,1);
                pixel(pos+x,y+4,arrow?15:1);
            }
        }
        pos+=6;
    }
}

// The arena chooser is a single cached 128x32 CI4 label. Refresh just its
// two end caps on submission, even if the cache survived a pad change.
extern "C" void nm_prompt_arena(uint8_t* ram, uint32_t texture) {
    using namespace megamix::prompts;
    if (texture < 0x80000400 || texture > 0x80800000-2096 || (texture&3)) return;
    const unsigned base=texture-0x80000000;
    auto byte=[&](unsigned offset)->uint8_t& { return ram[(base+offset)^3]; };
    if (byte(0)!='T' || byte(1)!='E' || byte(2)!='X' || byte(5)!=128 ||
        byte(7)!=32 || byte(8)!=4 || byte(11)!=16) return;
    for (unsigned side=0;side<2;++side) {
        const auto key=current(8+side);
        const auto tile=raster(key);
        // The label has a greyscale palette with yellow at 2. Preserve
        // it for the original C buttons and use light keys for gamepads.
        for (int y=0;y<24;++y) for (int x=0;x<32;++x) {
            unsigned color=0;
            if (key.label.empty()) {
                int dx=side ? 15-x : x-16, dy=y-11;
                if (dx*dx+dy*dy<=121)
                    color=dx>=-5 && dx<=4 && std::abs(dy)<=(dx+6)*2/3 ? 1 : 2;
            } else {
                const int u=x*20/32, v=y*14/24;
                color=(tile[v*12+u/2]>>((u&1)?0:4))&15;
                if (color>1) color=15;
            }
            unsigned at=48+(4+y)*64+(6+84*side+x)/2;
            unsigned shift=(x&1)?0:4;
            byte(at)=uint8_t((byte(at)&~(15u<<shift))|(color<<shift));
        }
    }
}
