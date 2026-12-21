#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"/../..
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
"${CXX:-clang++}" -std=c++20 -Ilib/RecompFrontend/lib/GamepadMotionHelpers \
    -Ilib/N64ModernRuntime/ultramodern/include -Ilib/RecompFrontend/recompinput/include \
    -Ilib/N64ModernRuntime/thirdparty linux/megamix/prompts{,_test}.cpp \
    $(pkg-config --cflags --libs sdl2) -o "$tmp/pad"
"$tmp/pad" "$tmp"
