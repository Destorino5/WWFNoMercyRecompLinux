#pragma once
#include <cstdint>

namespace megamix::revenge {
// A binding is for one editable command in the live match. Several commands
// may use a single source motion. An exact binding preserves the leading
// attacker's raw 98-byte pose stream. No Mercy supplies combat rules, counters, pins
// and submissions. See cutter.h for commands with private motion pairs.
struct Binding {
    uint16_t command, sourceIndex, sourceFile, masterIndex, nativeFile;
    bool equivalent;
};

inline constexpr Binding ddpBindings[]{
    {  1,   0, 0x122e, 0x00fa, 0x3377, false}, // Overhand Punch
    {  2,   2, 0x1242, 0x00a0, 0x338d, true }, // Head Butt 02
    {  3,   4, 0x1250, 0x010e, 0x339f, false}, // Scoop Slam
    {  4,   4, 0x1250, 0x010e, 0x339f, false}, // Scoop slam
    {  5,   6, 0x14d4, 0x40a6, 0x368d, false}, // Shoulder Thrusts
    { 10,  16, 0x1350, 0x3fe8, 0x3483, true }, // Front grapple and reversal
    { 15,  26, 0x1366, 0x401a, 0x34c5, false}, // Jawbreaker
    { 20,  46, 0x1276, 0x40b0, 0x33bd, false}, // Snap Suplex
    { 25,  36, 0x14b4, 0x0168, 0x364b, false}, // Belly to Back Suplex
    { 30,  46, 0x1276, 0x40b0, 0x33bd, false}, // Snap Suplex
    { 35,  56, 0x148e, 0x029e, 0x3625, false}, // Front Face Pancake 01
    { 40,  66, 0x14a6, 0x0208, 0x363b, false}, // DDT 02
    { 45,  76, 0x136c, 0x0302, 0x3611, false}, // Manhattan Drop
    { 50,  86, 0x137e, 0x407e, 0x33dd, false}, // Piledriver 04
    { 55, 120, 0x14aa, 0x026c, 0x363f, false}, // Falling Neck Breaker
    { 60,  66, 0x14a6, 0x0208, 0x363b, false}, // DDT 02
    { 70, 116, 0x156e, 0x0884, 0x37d6, true }, // 3/4 Turn Neckbreaker
    { 72, 116, 0x156e, 0x0884, 0x37d6, true }, // 3/4 Turn Neckbreaker
    { 73, 122, 0x157e, 0x09f6, 0x382c, true }, // Rear weak grapple
    { 74, 126, 0x167a, 0x0a28, 0x384e, false}, // School Boy
    { 75, 124, 0x1648, 0x09ba, 0x383a, true }, // Abdominal Stretch
    { 76, 126, 0x167a, 0x0a28, 0x384e, false}, // School Boy
    { 77, 128, 0x15a6, 0x0b72, 0x388a, true }, // Pump Handle Suplex
    { 78, 128, 0x15a6, 0x0b72, 0x388a, true }, // Pump Handle Suplex
    { 79, 130, 0x15ca, 0x0bb8, 0x3860, true }, // Reverse Suplex
    { 80, 130, 0x15ca, 0x0bb8, 0x3860, true }, // Reverse Suplex
    { 81, 134, 0x15c0, 0x0a1e, 0x385c, true }, // Pendulum Back Breaker
    { 83, 134, 0x15c0, 0x0a1e, 0x385c, true }, // Pendulum Back Breaker
    { 84, 136, 0x16a6, 0x0bfe, 0x39ab, false}, // Counter Elbow Strike
    { 85, 138, 0x16a4, 0x0c12, 0x39a9, false}, // Counter Groin Kick
    { 86, 140, 0x170c, 0x0c4e, 0x3a19, false}, // Back Toss 01
    { 88, 147, 0x171d, 0x0cd0, 0x3a26, false}, // Monkey Toss
    { 90, 154, 0x1756, 0x0d66, 0x3a77, false}, // Tilt A Whirl Sideslam
    { 92, 161, 0x1770, 0x0c44, 0x3a4f, false}, // Back Body Flip
    // Four moves share this wind-up. Only this one also matches both
    // Revenge continuation files 1763/1764 (No Mercy 3A83/3A84).
    { 94, 168, 0x1765, 0x0da2, 0x3a85, false}, // Press 3/4 Neck Breaker
    {104, 171, 0x1c19, 0x0e06, 0x412c, true }, // Running Neck Breaker
    {105, 173, 0x1c25, 0x0e60, 0x417c, true }, // Running rear grapple
    {108, 175, 0x190d, 0x0eec, 0x3cd4, false}, // Shoulder Thrusts
    {113, 185, 0x1903, 0x0ece, 0x3cca, false}, // Knee Strikes
    {118, 195, 0x1935, 0x0f8c, 0x3cf0, true }, // Superplex
    {123, 205, 0x194b, 0x0f28, 0x3d0a, true }, // Double Underhook Suplex
    {128, 215, 0x195b, 0x104a, 0x3d2a, false}, // 3/4 Turn Neck Breaker
    {129, 215, 0x195b, 0x104a, 0x3d2a, false}, // 3/4 Turn Neck Breaker
    {130, 217, 0x1965, 0x1054, 0x3d5a, true }, // Rear turnbuckle neckbreaker
    {132, 221, 0x1965, 0x1054, 0x3d5a, true }, // Rear turnbuckle neckbreaker
    {134, 225, 0x1965, 0x105e, 0x3d52, true }, // Rear turnbuckle neckbreaker
    {136, 229, 0x1965, 0x105e, 0x3d52, true }, // Rear turnbuckle neckbreaker
    {138, 225, 0x1965, 0x105e, 0x3d52, true }, // Rear turnbuckle neckbreaker
    {139, 229, 0x1965, 0x105e, 0x3d52, true }, // Rear turnbuckle neckbreaker
    {141, 235, 0x1979, 0x1086, 0x3d6a, false}, // Rack Em Up
    {142, 237, 0x197d, 0x109a, 0x3d6c, false}, // Super Back Drop
    {145, 243, 0x1c5c, 0x10b8, 0x41bb, false}, // Club to Chest
    {146, 245, 0x1c58, 0x10c2, 0x41b9, false}, // Suplex to Inside
    {148, 249, 0x1c62, 0x10e0, 0x41c1, false}, // Suplex Reverse to Outside
    {149, 251, 0x1c6c, 0x10ea, 0x41c9, false}, // Arm Breaker
    {150, 253, 0x1c66, 0x111c, 0x41cb, false}, // Suplex to Outside
    {152, 257, 0x1c70, 0x1144, 0x41db, false}, // Suplex Reversal to Suplex Inside
    {153, 259, 0x18ad, 0x114e, 0x3c60, false}, // counter
    {155, 359, 0x19f7, 0x2d50, 0x3dfd, false}, // Mounted Position Punching
    {157, 367, 0x1b15, 0x2e0e, 0x402a, false}, // Knee Smash
    {163, 271, 0x1c90, 0x11e4, 0x41f2, false}, // Double Suplex
    {164, 274, 0x1c96, 0x120c, 0x4204, false}, // Double Atomic Drop
    {165, 277, 0x1c9f, 0x1234, 0x420a, false}, // Double Powerbomb
    {172, 297, 0x110e, 0x12b6, 0x3325, false}, // Elbow strike
    {173, 297, 0x110e, 0x12b6, 0x3325, false}, // Elbow Strike
    {174, 298, 0x1124, 0x132e, 0x333c, false}, // Front Kick 01
    {175, 299, 0x1127, 0x1356, 0x3340, false}, // Front Kick 05
    {176, 299, 0x1127, 0x1356, 0x3340, false}, // Front kick
    {177, 301, 0x1124, 0x132e, 0x333c, false}, // Front Kick 01
    {178, 299, 0x1127, 0x1356, 0x3340, false}, // Front kick
    {179, 299, 0x1127, 0x1356, 0x3340, false}, // Front kick
    {180, 302, 0x1881, 0x14d2, 0x3bf2, true }, // Strike counter
    {182, 304, 0x18ab, 0x15d6, 0x3c5e, false}, // counter
    {183, 306, 0x188f, 0x1536, 0x3c36, false}, // Elbow Crush Counter
    {184, 308, 0x1897, 0x1554, 0x3c3e, false}, // Manhattan Drop Counter
    {185, 308, 0x1897, 0x1554, 0x3c3e, false}, // Manhattan drop counter
    {186, 310, 0x17b2, 0x19dc, 0x3ab6, false}, // Standing Clothesline 01
    {188, 313, 0x17ba, 0x1838, 0x3ac4, false}, // Punch 01
    {190, 335, 0x17b8, 0x19aa, 0x3ac1, false}, // Spinning Clothesline
    {192, 316, 0x181f, 0x1c5c, 0x3b98, false}, // Shoulder Block
    {194, 319, 0x1805, 0x1b58, 0x3b7a, false}, // Elbow Attack 01
    {196, 322, 0x1822, 0x1aae, 0x3ba1, false}, // Back Elbow Smash 01
    {198, 316, 0x181f, 0x1c5c, 0x3b98, false}, // Shoulder Block
    {200, 319, 0x1805, 0x1b58, 0x3b7a, false}, // Elbow Attack 01
    {202, 322, 0x1822, 0x1aae, 0x3ba1, false}, // Back Elbow Smash 01
    {204, 316, 0x181f, 0x1c5c, 0x3b98, false}, // Shoulder block
    {205, 335, 0x17b8, 0x19aa, 0x3ac1, false}, // Spinning Clothesline
    {207, 336, 0x184c, 0x1e32, 0x3bed, false}, // Boot to Face
    {208, 337, 0x1836, 0x1e5a, 0x3bd8, true }, // Roll
    {209, 338, 0x1b93, 0x1eaa, 0x4089, false}, // Elbow Drop 03
    {210, 339, 0x1b94, 0x1f90, 0x408a, false}, // Stomp 01
    {211, 340, 0x1bae, 0x1fb8, 0x40a6, false}, // Elbow Drop 01
    {212, 349, 0x1c7b, 0x2026, 0x40aa, false}, // Stomp
    {213, 341, 0x1aae, 0x2102, 0x3f4a, false}, // Jumping Punch
    {214, 342, 0x1ab3, 0x23b4, 0x3f7e, false}, // Soccer Kick 01
    {215, 340, 0x1bae, 0x1fb8, 0x40a6, false}, // Elbow Drop 01
    {216, 349, 0x1c7b, 0x2026, 0x40aa, false}, // Stomp
    {217, 436, 0x17cd, 0x23dc, 0x3d73, false}, // High Flipping Dropkick
    {218, 344, 0x1c72, 0x116c, 0x41dd, false}, // Knee Strike
    {219, 345, 0x1c75, 0x1180, 0x41e0, false}, // Weak
    {222, 348, 0x1c7a, 0x1194, 0x41e3, false}, // Kick
    {223, 349, 0x1c7b, 0x11b2, 0x41e4, false}, // Stomp
    {224, 350, 0x1d11, 0x344e, 0x4310, false}, // Taunt 011
    {226, 351, 0x1d36, 0x3700, 0x432e, false}, // Taunt 014
    {227, 352, 0x1d49, 0x3b06, 0x4338, false}, // Taunt 025
    {228, 352, 0x1d49, 0x3b06, 0x4338, false}, // Taunt 025
    {229, 352, 0x1d49, 0x3b06, 0x4338, false}, // Taunt 025
    {230, 353, 0x1d36, 0x3b06, 0x4338, true }, // Selected Revenge taunt
    {231, 354, 0x1d98, 0x3d68, 0x4376, true }, // Crouching taunt 02
    {232, 355, 0x1daf, 0x3e26, 0x4384, false}, // Taunt 003
    {233, 356, 0x1dc9, 0x2c56, 0x42fb, false}, // Taunt 005
    {234, 357, 0x1dd5, 0x3e6c, 0x438e, false}, // Taunt 009
    {235, 358, 0x1d36, 0x3b06, 0x4338, true }, // Selected Revenge taunt
    {236, 359, 0x19f7, 0x2d50, 0x3dfd, false}, // Mounted Position Punching
    {238, 363, 0x1a2b, 0x2dbe, 0x3e67, false}, // Sitting Reverse Armbar
    {240, 367, 0x1b15, 0x2e0e, 0x402a, false}, // Knee Smash
    {242, 371, 0x1b37, 0x2ea4, 0x404c, false}, // Single Crab
    {256, 385, 0x1bbb, 0x2fa8, 0x40bc, false}, // Flying Clothesline
    {257, 387, 0x1bbb, 0x2fa8, 0x40bc, false}, // Flying Clothesline
    {261, 393, 0x1bf5, 0x3016, 0x40fb, false}, // Back Elbow Drop
    {263, 407, 0x1bbb, 0x2fa8, 0x40bc, false}, // Flying Clothesline
    {264, 409, 0x1c09, 0x3020, 0x40da, false}, // Body Splash
    {265, 413, 0x1c37, 0x30fc, 0x41a0, false}, // Baseball Slide
    {266, 415, 0x1c2f, 0x3110, 0x4198, false}, // Diving Body Press
    {268, 419, 0x1c40, 0x3188, 0x41a8, false}, // Vaulting Body Press
    {271, 422, 0x1c4f, 0x31ec, 0x41b4, false}, // Dropping Elbow
    {279, 433, 0x1cc7, 0x328c, 0x422c, false}, // Doomsday Device
    {280, 434, 0x1cc7, 0x328c, 0x422c, false}, // Doomsday Device
    {287,  86, 0x137e, 0x407e, 0x33dd, false}, // Piledriver
};

static_assert([] {
    unsigned last = 0;
    for (auto b : ddpBindings) {
        if (b.command <= last || b.command >= 548 || b.sourceIndex >= 763 ||
            !b.masterIndex || b.masterIndex >= 16820 || b.nativeFile < 0x3322 ||
            b.nativeFile >= 0x4474) return false;
        last = b.command;
    }
    return true;
}());
} // namespace megamix::revenge
