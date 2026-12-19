# WWF No Mercy Recompiled for Linux

This is the native x86-64 Linux fork of [jessetbh's No Mercy Recompiled](https://github.com/jessetbh/WWFNoMercyRecomp).
It runs through SDL2 and Vulkan. Bring your own **WWF No Mercy (USA) Rev 1** ROM.
The original USA revision and other regions will fail validation.

## Play on Bazzite or desktop Linux

1. Extract the entire Linux `.tar.gz` archive into a writable folder such as `~/Games`. Keep the files together.
2. In Desktop Mode, run **NoMercyRecompiled**, choose **Load ROM**, and select your `.z64`, `.n64`, `.v64` or `.zip` file. A ZIP must contain one 32 MiB ROM in one of those formats. Choose **Start Game** after import.
3. For Gaming Mode, use Steam's **Add a Non-Steam Game** and browse to the extracted **NoMercyRecompiled** executable. Leave **Force the use of a specific Steam Play compatibility tool** unchecked. Set Launch Options to `--start` to skip the launcher once you have imported your ROM.
4. Use a Gamepad layout in Steam Input. The D-pad moves your wrestler. Change bindings under **Controls**. Remove `--start` to get back to the launcher on the next run.

If the desktop file picker is unavailable, open a terminal in the extracted directory and supply the path directly.

```sh
./NoMercyRecompiled --rom "$HOME/Downloads/WWF No Mercy (USA) (Rev 1).zip"
./NoMercyRecompiled --start
```

The first command imports and launches the game. The second is for future sessions. You can also run the executable without arguments to open the launcher. Run `chmod +x NoMercyRecompiled` if your extractor lost its executable permission.

## 60 FPS test

Extract the test build to a separate directory. Start with Quick Match disabled and ray tracing off. If you already imported the ROM, run this from the extracted folder.

```sh
./NoMercyRecompiled --native-60 --start
```

In Steam, add `--native-60 --start` to the native executable's Launch Options. Omit `--start` to open the launcher. The saved frame rate stays in your profile. Restart without `--native-60` to restore it. Both builds share saves and mods by default. For a separate profile, set `APP_FOLDER_PATH` to a new directory and import the ROM there.

Matches target **60 game-rendered frames per second**. Each 30 Hz game update can supply two draws. For the extra draw the game interpolates joint angles, hip positions and the camera, solves the skeleton and builds another display list. Inputs, hit detection, AI and timers still advance at 30 Hz. This can add up to one 60 Hz frame of visual delay. Pauses and camera cuts can fall back to the original cadence. Some effects, props and HUD animations still update at 30 Hz.

The experiment overrides the saved frame rate for this session. Adaptive and Steady use their 60 FPS sample budget. Full and Reuse have similar costs in matches because both trace each game draw. If a frame is late, the game can skip the extra draw to preserve match speed. Sustained overload can still slow the game down.

### Test 3 changes

- RT64 interpolates 3D menu models and entrances up to 60 FPS. It stops generating extra frames when the match takes over. Prerecorded clips and some 2D menu animations keep their original cadence.
- The widescreen HUD anchors each tag partner's name, meter and command to the same side, even when “GET IN!” flashes beside the clock.
- Arena lighting now tracks the layers drawn into the same buffer. This prevents a screen refresh between layers from applying the crowd darkening twice. All four RT sampling options are still available.

### Test 2 changes

- The renderer picks up the newly latched framebuffer during 60 FPS matches. Scanning out the previous buffer could show the arena background before the ring, wrestlers and HUD were finished.
- Both draws keep the same visibility and draw order. The game restores the original model and camera data in RT64 after the extra draw. The extra pose follows the hips so a change of animation origin during a move cannot pull the wrestler sideways.
- To try softer shadows, run `./NoMercyRecompiled --native-60`, open **Settings → Graphics**, turn on **Ray tracing**, choose **RT sampling → Steady** and press **Apply**. Choose **Adaptive** to compare using the same number of rays. The two builds share a profile by default. Switch back to Adaptive before returning to an older build that lacks Steady.

### Playtest checklist

- [ ] Watch the rotating model in character select, the entrance camera and the transition to the opening bell. Finish a match and check character select again.
- [ ] With Steady RT, try a SmackDown tag match against the CPU. Call your partner in several times and watch all four meters and the clock. Pan past the stands, signs and stage, then compare with RT off.
- [ ] In Exhibition, check one minute of uninterrupted match time. Compare running the ropes and the bell with the normal build.
- [ ] Try strikes, weak and strong grapples, reversals, rope breaks, a kick-out and a three-count. Check controller response and contact sounds.
- [ ] Watch the hands, shoulders, feet, shadows, ropes and HUD during throws, pins and camera cuts. Pause and resume mid-move.
- [ ] Try a tag or four-player match. Check every wrestler, partner changes and a crowd of bodies near a corner.
- [ ] Leave the ring, check the count-out and switch to a backstage area where allowed. Finish, return to the menu, start a rematch and check the save.
- [ ] With RT off, climb a corner and dive outside. Watch for frames where the nameplates, models or ring disappear. Try a grapple as the camera changes angle.
- [ ] With Ultra RT, compare Adaptive and Steady in the same venue. Stand still, then walk along the ropes and perform a throw. Look for shimmer near the feet, trails after contact and changes in frame time. Record the venue, move, RT setting and whether restarting without the flag fixes any problem.

### Saves and mods

The default folder is `~/.config/NoMercyRecompiled/` or `$XDG_CONFIG_HOME/NoMercyRecompiled/`. The game keeps the validated local copy of your ROM here. Back up `saves/` before moving to another PC. User mods go in `mods/`. Use `APP_FOLDER_PATH` to choose a different directory, or create `portable.txt` beside the executable to keep everything there. Portable mode takes priority.

Run `./NoMercyRecompiled --config-dir` to print the active folder. Quick Match has its own settings in `mod_config/aki_quickmatch.json`. Use **Mods → Quick Match (testing) → Configure** to choose a venue, match and demo length. Back saves the choices. Turn off **Enabled** for the normal title screen.

### Washed-out picture after a restart

Earlier builds could enable HDR when you selected Max. Linux presets now leave HDR alone. A previous HDR choice remains in `graphics.json`. If the picture looks grey, try `WCW_HDR=0 ./NoMercyRecompiled` from the extracted folder or `WCW_HDR=0 %command%` in Steam. The override lasts for that launch.

For a permanent change, open **Settings → Graphics → HDR output**, select **Off**, press **Apply**, then quit and relaunch. The **Active** label shows the current Vulkan output. The game log also reports it on the `[linux graphics]` line. You can leave desktop HDR enabled and use ray tracing with SDR output.

To reset all graphics, close the game and run `./NoMercyRecompiled --reset-graphics` once. It moves `graphics.json` and `graphics.json.bak` into a new `graphics-backup-*` folder and launches with defaults. Renaming just the main file can reload the old choices from the backup. Your saves, imported ROM, other settings and mods stay in place.

### Graphics and sound

- Use a Vulkan 1.2 driver. The Linux build uses RT64's Vulkan renderer.
- HDR is experimental. Enable it in your compositor and in the game, then restart. The game requests linear scRGB and falls back to SDR on unsupported Vulkan surfaces.
- The optional CRT filter needs `librashader.so`. It can be bundled in `lib/` or installed on the system. Game audio uses the recompiled RSP. Optional MP3 conversion packs use libsndfile 1.2 or newer with MPEG support.
- This build uses the system SDL2 runtime (2.26+ or an SDL2 compatibility library), FreeType, D-Bus, libsndfile, libstdc++ and glibc. A desktop portal provides the file chooser. For missing libraries, run `ldd ./NoMercyRecompiled` from the game directory. A recent Linux distribution is recommended.
- For a short diagnostic run, use `WCW_HEALTH_LOG=1 WCW_AUDIO_LOG=1 ./NoMercyRecompiled --start >nomercy.log 2>&1`. Logs can include local filenames.

## Vulkan ray tracing

In **Settings → Graphics**, select the **Enhanced RT** preset and apply. This starts
with Balanced shadows and ambient occlusion. You can also turn on **Ray Tracing (Experimental)** separately to keep your existing resolution and frame rate.
The regular Enhanced preset stays on raster lighting.

| Quality | What changes |
| --- | --- |
| Performance | Reduced trace resolution and no ambient occlusion |
| Balanced | Reduced trace resolution with soft contact shading |
| Quality | Full trace resolution through 1440p and more detailed shadows |
| Ultra | Full trace resolution at any size and more rays per pixel |

RT64 uses Vulkan 1.2, `VK_KHR_ray_query`, `VK_KHR_acceleration_structure`, device
addresses, scalar buffer layout and nonuniform texture indexing. Unsupported devices
keep the ordinary renderer. HDR is independent of ray tracing. Try a match in the
No Mercy arena to check the shadows under the wrestlers. Larger resolutions and
higher frame rates increase the cost.

For a comparison, set Steam launch options to `WCW_RT=1 WCW_RT_SPLIT=1 %command% --start`.
Only the right half receives the lighting pass. After testing, return to `--start`.
For recovery, `WCW_RT=0 %command% --start` skips ray tracing pipeline creation even
if your saved preset enables it.

### RT sampling

Choose **Settings → Graphics → RT sampling** while ray tracing is on. Press **Apply**
to change how often lighting updates. This setting leaves the game's resolution,
the preset's trace resolution and the frame rate target alone.

- **Adaptive** is the default, including for existing profiles. It traces each
  pose and reduces samples per frame at higher frame rate settings. This can
  make soft shadows grainier, especially in motion.
- **Full** uses the full sample count for every pose. This is the most demanding option.
- **Reuse** can skip tracing interpolated frames and reuse the previous lighting.
  This saves work but shadows can trail moving objects.
- **Steady** uses Adaptive's ray count for each pose. It keeps the sampling
  pattern fixed, softens shadows and contact shading, and filters the current
  frame without blending in previous poses. This reduces shimmer and leaves
  lighter shadows. A little static grain can remain. Moving geometry can still
  change the shadow edges.

| Ultra sampling | Base shadow samples per light | Ambient occlusion samples |
| --- | ---: | ---: |
| Adaptive or Steady at 30 FPS | 4 | 8 |
| Adaptive or Steady at 60 FPS | 2 | 4 |
| Adaptive or Steady at 120 FPS | 1 | 2 |
| Full or Reuse, per traced frame | 4 | 8 |

Light weights can multiply the shadow counts. Adaptive and Steady keep at least one sample
for each enabled effect. Primary rays, geometry updates and filtering still cost
time on each traced frame. If Ultra is slow, try Reuse or lower the RT quality.

Remove any `WCW_RT_TRACE_GENERATED` launch override to use the menu. A value
of `0` forces Reuse and `1` forces Full. The `WCW_RT_SAMPLES` and
`WCW_RT_AO_SAMPLES` overrides still set explicit per-trace counts.

For diagnostics, run `WCW_RT_LOG=1 ./NoMercyRecompiled --start 2>rt.log` and enter a match.
Look for `Vulkan trace dispatched` and `Vulkan sampling` to see the first trace size and sample counts.
The startup message `Vulkan inline ray queries ready` only confirms pipeline setup.

## Build from source

Use a Git checkout with submodules. The GitHub source ZIP omits the pinned dependencies. On Debian 13 the build dependencies can be installed with these commands.

```sh
sudo apt install build-essential git clang cmake ninja-build python3 pkg-config patch \
    libsdl2-dev libdbus-1-dev libfreetype6-dev libsndfile1-dev libvulkan-dev zstd
git clone --recursive https://github.com/Destorino5/WWFNoMercyRecompLinux.git
cd WWFNoMercyRecompLinux
python3 -B linux/build.py "/path/to/your/WWF No Mercy (USA) (Rev 1).zip"
```

The script also accepts uncompressed dumps in any of the three byte orders. It verifies the big-endian SHA-1 `91cee3d096f4a76644d8b35b9aead6448909abd1` before building. It fetches the pinned N64Recomp source, builds both recompiler tools, regenerates the game and audio code locally, runs the required repairs and audits, builds the native executable and creates the player archive. Use `-j 2` on machines with limited RAM.

- Run `build-linux/NoMercyRecompiled` to test the build. The distributable is `build-linux/NoMercyRecompiled-Linux-x86_64.tar.gz`.
- The package includes the executable, project assets, controller mappings, CRT presets, notices and this guide. Keep your ROM, generated sources and saves private. The build uses a temporary ROM copy and keeps generated code under the ignored `build-linux/generated/` directory.
- To include the optional CRT library, pass `--crt-package /path/to/librashader-0.12.1-1-x86_64.pkg.tar.zst` to the build script. Only the [Arch Linux x86-64 package](https://archive.archlinux.org/packages/l/librashader/) with SHA-256 `aa26136a93d307e42cb4c11471f74cd0277abec780063701123581d2847ef66c` is accepted. The library is [librashader 0.12.1](https://github.com/SnowflakePowered/librashader/tree/librashader-v0.12.1). See `licenses/librashader/` in bundles that include it. The DLL mentioned in `crt/NOTICE.md` is used by the Windows build.
- The Linux patches apply to build-directory copies of the pinned submodules. The originals stay clean. After updating a submodule, check for patch failures during CMake configuration.
- Run `python3 -B -m unittest discover -s linux` for the build helper tests. The game build also runs the upstream runtime, frontend, renderer and music tests.
- Run `python3 -B linux/check_native60.py "/path/to/game.zip"` to compare two isolated Quick Match runs. Add `--binary /path/to/NoMercyRecompiled` to check a package. This forces every eligible extra draw with `NM_NATIVE_60_FIXED=1` and compares game updates and submitted poses using `NM_NATIVE_60_LOG=1`. Leave both off for regular play. Use a stopwatch or frame-time capture for actual speed.
- On a Vulkan ray query device with a desktop session, run `python3 -B linux/check_vulkan.py "/path/to/game.zip"`. It starts two automatic matches in a temporary profile, checks the Balanced trace dispatch and checks the raster override. Add `--sampling` to check the Ultra sample counts at 30, 60 and 120 FPS. You can pass `--binary /path/to/NoMercyRecompiled` to test an extracted package.

[Port source and issue tracker](https://github.com/Destorino5/WWFNoMercyRecompLinux) · [Upstream project](https://github.com/jessetbh/WWFNoMercyRecomp) · The port retains the upstream license in `COPYING`.
