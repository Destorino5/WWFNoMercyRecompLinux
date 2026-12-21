#!/usr/bin/env bash
set -eu
# Use generated units from an existing Linux build. No copy of either game
# is stored in the checkout by this test.
root="$(cd "$(dirname "$0")"/../.. && pwd)"
build="$root/build-linux"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
opts=(-ffunction-sections -fdata-sections -I"$root/linux"
    -I"$root/lib/N64ModernRuntime/N64Recomp/include"
    -I"$build/generated/RecompiledFuncs")
for id in 6 7 22 34; do
    "${CC:-clang}" "${opts[@]}" -c "$build/megamix/funcs_$id.c" -o "$tmp/$id.o"
done
"${CXX:-clang++}" "${opts[@]}" -std=c++20 "$tmp"/*.o "$root"/linux/megamix/{cutter_test,revenge,walk}.cpp \
    -Wl,--gc-sections -o "$tmp/test"
"$tmp/test" "$1"
