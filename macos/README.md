# AKI Megamix on Apple silicon

Test 12.6 targets macOS 14 or later. See [ReadMe.txt](ReadMe.txt) for first launch and testing.

## Test 12.6

The quit report from 12.5.2 shows the RT64 Workload thread draining its autorelease pool. The Metal command list retains its buffer and both auxiliary encoders until their explicit releases. A submit-local pool drains temporary objects. The GPU holds references to page resources until it completes the command buffer.

SDL orders the Metal window on screen after Cocoa receives its regular window role and accessibility subrole. The startup log records the window ID, level and role. Verify thumbnail discovery using lwouis’s AltTab on macOS.

The media picker runs as a nonblocking AppKit sheet. The presenter polls its completion on subsequent frames. Entrance file status checks run in the background. Trackpad momentum is bounded and horizontal or zero wheel deltas leave the page alone. If the launcher hangs, collect an Activity Monitor sample and keep the log from that run. See the [test checklist](../docs/megamix-test-12.6.md).

## Test 12.5 Mac build 2

Three launch reports pointed to the same attempted write to the signed game function at guest address `0x800012B0`. Camera, Cheats and Quick Match all register hooks there. The Mac build now generates a dispatch slot for each recompiled function after the Megamix edits. Direct calls and overlay lookups still use the original function address. Mod loading updates the destination in data memory. Unloading clears every slot before releasing the generated code, including hooks that have no explicit replacement record. A mod targeting an unsupported native routine fails to load safely.

A separate report showed the renderer raising a Cocoa window on a worker thread. Launcher errors now go through the frontend's main-queue alert helper. The Finder log records mod loading and game entry.

Run `python3 -B macos/test_dispatch.py` with Clang to check direct calls, overlay-style indirect calls, replacement, rollback and incompatible generated signatures without a ROM. On a Mac, try AKI Megamix in a new profile before loading the first cartridge. The missing-ROM prompt should dismiss and return to the launcher. Then import both cartridges and launch each mode with the bundled mods enabled, quitting between runs.

## Renderer and profile

The app uses SDL2, Cocoa and RT64's Metal backend. The UI and Metal drawable use backing pixels, including when a Retina window moves between displays. Mouse coordinates are converted in the UI event copy. The game keeps its own relative mouse motion. Game resources come from the bundle and user data goes to `~/Library/Application Support/NoMercyRecompiled/` by default.

The build reuses the Smooth 60 hooks, optional 2× interpolation, cartridge import, controls, HUD, entrances and pyro. The ray tracer requires acceleration structures and ray queries that Plume's Metal backend does not implement. The Linux HDR surface and CRT filter also require different backends. Unsupported choices are disabled. Local media playback can use an installed FFmpeg. The Mac app omits network importing.

## Building on a Mac

Use a native arm64 terminal with Xcode and its Metal tools, Git, CMake 3.24 or later, Ninja, Python 3.10+, patch, SDL2 2.26+ and FreeType. Use static arm64 libraries for a portable bundle. If using development dylibs, the resulting app will depend on those installations. Check with `otool -L` before moving the binary.

From the repo root, initialise the dependencies and supply your local US Rev 1 dump.

```sh
git submodule update --init --recursive
python3 macos/build.py "/path/to/No Mercy.zip" --art "/path/to/assets/megamix"
```

The optional art folder supplies local PNG portraits and broadcast graphics. Keep cartridge dumps, generated game units, private art and packaged builds outside version control. The build uses the existing game generator with its pinned tool revision. The renderer mirror under the build directory applies three checked patches to the pinned RT64 and Plume sources, leaving both checkouts clean.

## Cross build used for the first test

The first package was built on x86-64 Linux with Clang and LLD 19, a macOS 15.5 SDK, SDL2 2.32.10 and FreeType 2.13.3. Point a Darwin CMake toolchain at the SDK, arm64 static dependencies and LLVM tools. Use an arm64-apple-macos14.0 target for C, C++, Objective-C and Objective-C++. Use host tools for code generation.

```sh
python3 macos/build.py "/path/to/No Mercy.zip" --generate-only
cmake -S macos/host -B build-macos/host -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-macos/host --target file_to_c spirv_cross_msl
export PATH="$PWD/build-macos/host:$PATH"
cmake -S . -B build-macos/target -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=14.0 -DMACOS_HOST_TOOLS="$PWD/build-macos/host" \
    -DNOMERCY_GENERATED_DIR="$PWD/build-macos/generated"
cmake --build build-macos/target --target NoMercyRecompiled
python3 macos/package.py build-macos/target/NoMercyRecompiled \
    --art "/path/to/assets/megamix" --rcodesign "/path/to/rcodesign" \
    --output build-macos/NoMercyRecompiled-Megamix-Test12.6-macOS-arm64.zip
```

Pass `--notice` once per additional static dependency licence. Cross builds use RT64's pinned Linux DXC and SPIRV-Cross to embed the Metal shader sources. Metal compiles them on the Mac and the renderer shares libraries across shader variants. Native Xcode builds use precompiled metallibs. The package check verifies the ad hoc CodeDirectory, property list and all sealed resources. On the Mac, run `codesign --verify --strict --verbose=2 NoMercyRecompiled.app` on the extracted app. Only a Mac can test Metal compilation, rendering, audio, controller behaviour and pacing.
