#pragma once
#include "recompinput/input_types.h"
#include <array>
#include <string_view>
#include <cmath>

namespace megamix::prompts {
using namespace recompinput;
enum class Family : unsigned { Auto, Steam, Xbox, Original };
using Image = std::array<uint8_t,192>;

// The guest's $ escape takes a base-36 index into 4993. Only the first
// sixteen are buttons. Arrow keys and C buttons have distinct indices.
constexpr GameInput binding[] {
    GameInput::A,GameInput::B,GameInput::L,GameInput::R,GameInput::Z,GameInput::COUNT,
    GameInput::C_UP,GameInput::C_DOWN,GameInput::C_LEFT,GameInput::C_RIGHT,
    GameInput::DPAD_UP,GameInput::DPAD_DOWN,GameInput::DPAD_LEFT,GameInput::DPAD_RIGHT,
    GameInput::START,GameInput::COUNT
};

struct Key {
    std::string_view label;
    unsigned color=14;
    bool round=false;
    bool operator==(const Key&) const = default;
};

inline Family identify(Family requested, unsigned vendor, std::string_view name, int type) {
    if (requested!=Family::Auto) return requested;
    if (vendor==0x28de || name.find("Steam")!=name.npos) return Family::Steam;
    if (type==SDL_CONTROLLER_TYPE_PS4 || type==SDL_CONTROLLER_TYPE_PS5 ||
        type==SDL_CONTROLLER_TYPE_PS3 || type==SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO)
        return Family::Original;
    return Family::Xbox;
}

inline Key key(Family family,InputField field) {
    if (family==Family::Original) return {};
    const bool steam=family==Family::Steam;
    const int b=field.input_id;
    if (field.input_type==InputType::ControllerAnalog) {
        if (b==SDL_CONTROLLER_AXIS_TRIGGERLEFT+1) return {"LT"};
        if (b==SDL_CONTROLLER_AXIS_TRIGGERRIGHT+1) return {"RT"};
        if (b==1 || b==-1) return {b>0?"L>":"L<"};
        if (b==2 || b==-2) return {b>0?"Lv":"L^"};
        if (b==3 || b==-3) return {b>0?"R>":"R<"};
        if (b==4 || b==-4) return {b>0?"Rv":"R^"};
        return {};
    }
    if (field.input_type==InputType::None) return {"-"};
    if (field.input_type!=InputType::ControllerDigital) return {};
    switch (b) {
        case SDL_CONTROLLER_BUTTON_A: return {"A",steam?14u:12u,true};
        case SDL_CONTROLLER_BUTTON_B: return {"B",steam?14u:10u,true};
        case SDL_CONTROLLER_BUTTON_X: return {"X",steam?14u:13u,true};
        case SDL_CONTROLLER_BUTTON_Y: return {"Y",steam?14u:11u,true};
        case SDL_CONTROLLER_BUTTON_BACK: return {steam?"<":"[]"};
        case SDL_CONTROLLER_BUTTON_START: return {steam?">":"="};
        case SDL_CONTROLLER_BUTTON_LEFTSTICK: return {"LS",14,true};
        case SDL_CONTROLLER_BUTTON_RIGHTSTICK: return {"RS",14,true};
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return {"LB"};
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return {"RB"};
        case SDL_CONTROLLER_BUTTON_DPAD_UP: return {"^"};
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return {"v"};
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return {"<"};
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return {">"};
        case SDL_CONTROLLER_BUTTON_PADDLE1: return {steam?"R4":"P1"};
        case SDL_CONTROLLER_BUTTON_PADDLE2: return {steam?"L4":"P2"};
        case SDL_CONTROLLER_BUTTON_PADDLE3: return {steam?"R5":"P3"};
        case SDL_CONTROLLER_BUTTON_PADDLE4: return {steam?"L5":"P4"};
        default: return {};
    }
}

inline std::array<uint8_t,7> letter(char c) {
    switch (c) {
        case 'A':return {14,17,17,31,17,17,17};
        case 'B':return {30,17,17,30,17,17,30};
        case 'X':return {17,17,10,4,10,17,17};
        case 'Y':return {17,17,10,4,4,4,4};
        case 'L':return {16,16,16,16,16,16,31};
        case 'R':return {30,17,17,30,20,18,17};
        case 'S':return {15,16,16,14,1,1,30};
        case 'T':return {31,4,4,4,4,4,4};
        case 'P':return {30,17,17,30,16,16,16};
        case '1':return {4,12,4,4,4,4,14};
        case '2':return {14,17,1,2,4,8,31};
        case '3':return {30,1,1,14,1,1,30};
        case '4':return {2,6,10,18,31,2,2};
        case '5':return {31,16,16,30,1,1,30};
        case '<':return {2,6,14,30,14,6,2};
        case '>':return {8,12,14,15,14,12,8};
        case '^':return {0,4,14,31,31,0,0};
        case 'v':return {0,0,31,31,14,4,0};
        case '=':return {0,31,0,31,0,31,0};
        case '[':return {31,16,16,16,16,31,0};
        case ']':return {0,31,1,1,1,1,31};
        default:return {0,0,0,31,0,0,0};
    }
}

// Hand-lettered at AKI's native CI4 resolution. The blitter consumes
// 20 by 14 pixels, skipping four columns of padding and two rows.
inline Image raster(Key k) {
    Image out{};
    if (k.label.empty()) return out;
    auto pixel=[&](int x,int y,unsigned index) {
        auto& pair=out[y*12+x/2];
        int shift=(x&1)?0:4;
        pair=uint8_t((pair&~(15<<shift))|(index<<shift));
    };
    const int radius=k.round ? 7 : 3;
    const int width=k.round && k.label.size()==1 ? 8 : 10;
    for (int y=0;y<14;++y) for (int x=10-width;x<10+width;++x) {
        int dx=std::max(0,std::abs(2*x-19)-2*(width-radius));
        int dy=std::max(0,std::abs(2*y-13)-2*(7-radius));
        if (dx*dx+dy*dy<=4*radius*radius)
            pixel(x,y,y==13?1:k.color);
    }
    int start=k.label.size()==1?7:3;
    for (auto c:k.label) {
        auto rows=letter(c);
        for (int y=0;y<7;++y) for (int x=0;x<5;++x)
            if (rows[y]&(16>>x)) {
                pixel(start+x,3+y,1);
                pixel(start+x+1,3+y,1);
            }
        start+=8;
    }
    return out;
}
}
