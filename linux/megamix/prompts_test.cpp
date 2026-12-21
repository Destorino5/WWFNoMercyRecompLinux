// Standalone SDL test with per-player profile fixtures and two real virtual pads.
#include "prompts.h"
#include "prompt_art.h"
#include "recompinput/players.h"
#include "recompinput/profiles.h"
#include <vector>
#include <cassert>
#include <iostream>
using namespace megamix::prompts;
using namespace recompinput;
namespace {
std::array<Player,4> ports{};
InputField mapping[4][num_game_inputs][2]{};
std::array<int,4> profilesByPort{0,1,2,3};
std::vector<uint8_t> ram(0x800000);
Image render(unsigned glyph) {
    unsigned tile=nm_prompt(ram.data(),glyph);
    Image result{};
    if (tile) {
        assert(tile==0x807d0100);
        for (unsigned i=0;i<192;++i) result[i]=ram[((tile-0x80000000)+i)^3];
    }
    return result;
}
}
namespace recompinput {
size_t players::get_max_number_of_players(){return 4;}
const Player& players::get_player(int slot,bool){return ports.at(slot);}
int profiles::get_input_profile_for_player(int slot, InputDevice device) {
    assert(device==InputDevice::Controller);
    return profilesByPort.at(slot);
}
InputField& profiles::get_input_binding(int p,GameInput g,size_t i) {
    assert(p>=0 && p<4 && i<2 && g<GameInput::COUNT);
    return mapping[p][unsigned(g)][i];
}
}
int main(int argc,char** argv) {
    assert(argc==2 && SDL_Init(SDL_INIT_GAMECONTROLLER)==0);
    init(argv[1]);
    auto xbox=Family::Xbox, steam=Family::Steam;
    assert(identify(Family::Auto,0x28de,"",0)==steam);
    assert(identify(Family::Auto,0,"Xbox",SDL_CONTROLLER_TYPE_XBOXONE)==xbox);
    assert(identify(steam,0,"Xbox",SDL_CONTROLLER_TYPE_XBOX360)==steam);
    assert(identify(Family::Auto,0,"",SDL_CONTROLLER_TYPE_PS5)==Family::Original);
    assert(render(0)==Image{});
    int idx[2];
    for (int i=0;i<2;++i) {
        idx[i]=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
                                        SDL_CONTROLLER_AXIS_MAX,SDL_CONTROLLER_BUTTON_MAX,0);
        auto* pad=SDL_GameControllerOpen(idx[i]);
        assert(pad);
        ports[i].controller=pad;
    }
    mapping[0][unsigned(GameInput::C_UP)][0]=InputField::controller_digital(SDL_CONTROLLER_BUTTON_Y);
    mapping[1][unsigned(GameInput::C_UP)][1]=InputField::controller_analog(SDL_CONTROLLER_AXIS_TRIGGERLEFT);
    mapping[0][unsigned(GameInput::Z)][0]=InputField::controller_digital(SDL_CONTROLLER_BUTTON_LEFTSTICK);
    refresh();
    assert(render(6)==raster({"Y",11,true}) && render(4)==raster({"LS",14,true}));
    assert(render(15)==Image{} && render(16)==Image{});
    // The sprite loader operates on the decoded face only.
    constexpr uint32_t src=0x80100000, at=0x100000;
    std::fill_n(ram.data()+at,176,0x66);
    ram[at+3]=ram[at+2]=15;ram[at]=32;
    auto original=ram;
    mapping[0][unsigned(GameInput::L)][0]=InputField::controller_analog(SDL_CONTROLLER_AXIS_TRIGGERLEFT);
    refresh();
    nm_prompt_sprite(ram.data(),0x49ec,src,135);
    nm_prompt_sprite(ram.data(),0x49e8,src,136);
    assert(ram==original);
    nm_prompt_sprite(ram.data(),0x49ec,src,136);
    assert(std::equal(ram.begin(),ram.begin()+at+8,original.begin()));
    assert(std::equal(ram.begin()+at+136,ram.end(),original.begin()+at+136));
    assert(ram!=original);
    ram=original;
    ram[at+3]='T';ram[at+2]='E';ram[at+1]='X';
    ram[at+6]=ram[at+4]=16;ram[at+11]=4;
    original=ram;
    nm_prompt_sprite(ram.data(),0x45ad,src,176);
    assert(std::equal(ram.begin(),ram.begin()+at+48,original.begin()));
    assert(std::equal(ram.begin()+at+176,ram.end(),original.begin()+at+176));
    assert(ram!=original);
    assert(cycle(0)=="Prompts  Steam");
    refresh();
    assert(render(6)==raster({"Y",14,true}));
    // Both category prompts are baked into the same cached menu texture.
    constexpr uint32_t tile=0x200000;
    auto cap=[&](int start) {
        std::vector<uint8_t> result;
        for(unsigned y=0;y<32;++y) for(unsigned x=0;x<16;++x)
            result.push_back(ram[(tile+48+y*64+start+x)^3]);
        return result;
    };
    uint8_t tex[]={'T','E','X',0,0,128,0,32,4,2,0,16};
    for(unsigned i=0;i<sizeof(tex);++i) ram[(tile+i)^3]=tex[i];
    mapping[0][unsigned(GameInput::C_LEFT)][0]=InputField::controller_analog(SDL_CONTROLLER_AXIS_RIGHTX,false);
    mapping[0][unsigned(GameInput::C_RIGHT)][0]=InputField::controller_digital(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
    refresh();
    nm_prompt_arena(ram.data(),0x80200000);
    auto left=cap(3),right=cap(45),centre=cap(24);
    assert(left!=right && centre==std::vector<uint8_t>(512));
    std::swap(mapping[0][unsigned(GameInput::C_LEFT)],mapping[0][unsigned(GameInput::C_RIGHT)]);
    refresh();
    nm_prompt_arena(ram.data(),0x80200000);
    assert(cap(3)==right && cap(45)==left && cap(24)==centre);
    auto second=SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(ports[1].controller));
    selected(second);
    assert(render(6)==raster({"LT"}));
    std::swap(ports[0],ports[1]);std::swap(profilesByPort[0],profilesByPort[1]);
    refresh();
    assert(render(6)==raster({"LT"}));
    mapping[1][unsigned(GameInput::C_UP)][0]=InputField::controller_digital(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
    refresh();
    assert(render(6)==raster({"RB"}));
    assert(cycle(0)=="Prompts  Xbox" && cycle(0)=="Prompts  N64");
    refresh();
    assert(render(6)==Image{});
    nm_prompt_arena(ram.data(),0x80200000);
    assert(cap(3)!=right && cap(45)!=left && cap(24)==centre);
    ram=original;
    nm_prompt_sprite(ram.data(),0x45ad,src,176);
    assert(ram==original);
    assert(cycle(0)=="Prompts  Auto");
    refresh();
    assert(render(6)==raster({"RB"}));
    for (int i=1;i>=0;--i) {
        SDL_GameControllerClose(ports[1-i].controller);
        ports[1-i].controller=nullptr;
        SDL_JoystickDetachVirtual(idx[i]);
        refresh();
        if (i) assert(render(6)==raster({"Y",11,true}));
    }
    assert(render(6)==Image{});
    auto attached=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
        SDL_CONTROLLER_AXIS_MAX,SDL_CONTROLLER_BUTTON_MAX,0);
    assert(attached>=0);
    ports[0].controller=SDL_GameControllerOpen(attached);
    assert(ports[0].controller);
    refresh();
    assert(render(6)==raster({"RB"}));
    SDL_GameControllerClose(ports[0].controller);
    ports[0].controller=nullptr;
    SDL_JoystickDetachVirtual(attached);
    SDL_Quit();
    std::puts("Two SDL pads, profiles, remapping, family changes, reassignment and reconnect passed");
}
