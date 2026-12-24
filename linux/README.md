# WWF No Mercy Recompiled for Linux

**AKI Megamix Test 12.6** · [Roster layout, WCW presentation and playtest checklist](../docs/megamix-test-12.6.md) · [New WWF slots, WCW graphics and playtest checklist](../docs/megamix-test-12.5.md) · [Roster audit, portraits, La Parka and playtest checklist](../docs/megamix-test-12.md) · [Revenge roster, SuperBrawl VIII and checklist](../docs/megamix-test-11.md) · [WCW 1998 4, Starrcade and the checklist](../docs/megamix-test-10.md) · [WCW 1998 3 and Bash at the Beach](../docs/megamix-test-9.md) · [Test 8.1 and entrance media backup](../docs/megamix-test-8.1.md) · [Glacier, WCW 1998 2 and Souled Out](../docs/megamix-test-8.md) · [Havoc and WCW walkout checklist](../docs/megamix-test-7.1.md) · [First WCW page and Halloween Havoc](../docs/megamix-test-7.md) · [Test 6.1](../docs/megamix-test-6.1.md) · [Revenge batches](../docs/aki-megamix-roadmap.md#revenge-import-plan)

Choose **AKI Megamix** for the expanded game. Move right from **SUPERSTARS 5** to **SUPERSTARS 6** for Funaki and the six staff members. Jacqueline and Debra join **LADIES**. The Fabulous Moolah joins **HIDDEN 1**. From **SUPERSTARS 1** press N64 **L** for **DAR**. Continue through **EWF**, **Raven’s Flock**, **nWo Wolfpac**, **nWo Hollywood** and the four **WCW 1998** pages. Set **nWo White** and **nWo Red** in **Entrances** to give Hollywood and Wolfpac their shared themes. Individual music assignments take priority. Kanyon and Mortis share a roster slot with separate media assignments. In Arena, use the controls shown beside the brand (mapped **C-left** or **C-right**) to switch between **WWF** and **WCW** for Nitro, Halloween Havoc, Souled Out, Bash at the Beach, Starrcade and SuperBrawl VIII. In **Entrances**, turn on **Copy to profile** and select **Save & close** to store existing and future assignments in the profile. Hover over **Shared** to check which wrestlers use the same file. **Start Game** keeps the original roster and save. Press N64 **Z** during a stage entrance to watch the video full screen and press it again to return. Without a movie, the screen uses the wrestler’s No Mercy reel or a Revenge faction badge. Each imported Revenge wrestler gets one of the two original entrance tracks when no local audio plays. To import a link, copy it and click **YouTube** on the wrestler’s row. See the Test 7–12.5 guides for the moves that use No Mercy equivalents and the tests still to play.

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

## Framerate and interpolation

Extract the archive into a separate directory and open **Settings → Graphics** in the launcher. Select the graphics preset first, then choose the two options below and press **Apply**. Choose a 120 Hz or faster display for the 120 FPS test. Run the game normally, or use `--start` to go straight to the game with your saved settings.

| Framerate | Interpolation | Match target | How the match is drawn |
| --- | --- | ---: | --- |
| 30 (Original) | Off | 30 FPS | One game draw per update |
| 30 (Original) | 2X | 60 FPS | The earlier smooth mode. RT64 generates one intermediate frame between game draws |
| 60 (Smooth) | Off | 60 FPS | Test 3 motion. The game builds an extra pose and draws the whole scene again |
| 60 (Smooth) | 2X | 120 FPS | RT64 adds one intermediate frame between each pair of Smooth draws |

**Smooth** calculates a halfway pose using joint angles, hip positions and camera motion. The game solves the skeleton and submits a second display list. This keeps body parts together better during complex moves than interpolating only in the renderer. Held props follow the hand on the extra pose. Free weapons with continuous motion get an intermediate position and rotation. All modes preserve the original 30 Hz controls, AI, collisions and match clock. Smooth can add up to one 60 Hz frame of visual delay.

**Interpolation** controls the additional RT64 frames above the chosen base rate. Smooth also samples the wrestler and camera during the stage, aisle and ring sections of Megamix solo entrances. The opening shot, 3D menus and stock entrances still use RT64 to reach 60 or 120 FPS. Prerecorded clips, some effects and 2D animations keep their original timing. Pauses, camera cuts and late frames can reduce the number of intermediate frames. A GPU under sustained load can still slow the game.

**Saved settings.** The Authentic preset uses 30 with interpolation off. Enhanced, Enhanced RT and Max use Smooth with interpolation off. Selecting 2X changes the preset to Custom. Old 120 FPS profiles open as 60 + 2X. With the legacy `--native-60` switch, old profiles open as 60 + Off. Once you apply the two controls, their saved values take priority. You can remove the switch from Steam. Both builds share settings, saves and mods by default. Set `APP_FOLDER_PATH` to a new directory for a separate profile.

**Ray tracing.** All four RT sampling options remain available. Try Steady for more stable shadows. Adaptive and Steady use the selected output target for their ray budget. Reuse can save more work at 120 FPS by reusing lighting on renderer-generated frames.

### Playtest checklist

- [ ] In the same match, compare 60 + Off with 60 + 2X. Check frame times, camera motion and the ropes during fast moves. Restart and verify both selections were retained.
- [ ] Compare 30 + 2X with 60 + Off. Both target 60 FPS. Check hands and feet during a grapple. Compare match speed against 30 + Off.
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
- Run `python3 -B linux/check_native60.py "/path/to/game.zip"` to compare 30 + Off and 60 + Off in isolated Quick Match runs. Add `--all-modes` on a 120 Hz or faster display to check both 2X modes as well. Add `--binary /path/to/NoMercyRecompiled` to check a package. This forces every eligible extra draw with `NM_NATIVE_60_FIXED=1` and compares game updates and submitted poses using `NM_NATIVE_60_LOG=1`. Leave both off for regular play. Use a stopwatch or frame-time capture for actual speed.
- On a Vulkan ray query device with a desktop session, run `python3 -B linux/check_vulkan.py "/path/to/game.zip"`. It starts two automatic matches in a temporary profile, checks the Balanced trace dispatch and checks the raster override. Add `--sampling` to check the Ultra sample counts at 30, 60 and 120 FPS. You can pass `--binary /path/to/NoMercyRecompiled` to test an extracted package.

[Port source and issue tracker](https://github.com/Destorino5/WWFNoMercyRecompLinux) · [Upstream project](https://github.com/jessetbh/WWFNoMercyRecomp) · The port retains the upstream license in `COPYING`.
