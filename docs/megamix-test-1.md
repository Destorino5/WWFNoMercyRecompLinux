# AKI Megamix Test 1 for Linux

This build tests two playable singles exhibitions and the first import from WCW/nWo Revenge. Use the [roadmap](aki-megamix-roadmap.md) for the longer-term roster and optional GameCube-style graphics plans. The graphics switch is future work.

## First launch

1. Extract the entire archive into a new directory. Keep Test 4 available for comparison. On Bazzite, start in Desktop Mode and run `NoMercyRecompiled` without Steam's `--start` option so the launcher appears. Choose **Load ROM** if you have not already imported **WWF No Mercy USA Rev 1**.
2. Start in **Settings → Graphics** with **Auto**, fullscreen, supersampling off, **60 (Smooth)**, **2X**, HDR off and **Steady** RT. Press Apply. If you changed HDR, restart the launcher. Set the display to at least 120 Hz. These settings target 120 FPS while keeping the original gameplay timing.
3. Choose **RAW / Tazz vs Kane**. You control Tazz. Let both entrances play. Try a grapple after the bell.
4. Restart and choose **Nitro / DDP vs Kane**. Select your **WCW/nWo Revenge USA** ZIP when prompted. This is an additional local import. It does not replace the No Mercy image. You control DDP.
5. Use **Start Game** for ordinary No Mercy. Disable the Quick Match testing mod for normal character selection. It launches a CPU demo with no HUD. Start a fresh process when switching exhibition cards.

For Steam Gaming Mode, use either `--megamix raw` or `--megamix nitro` as the launch option once the images are registered. The same executable supports two different competitors chosen from `tazz`, `kane` and `ddp` with either arena. The first is P1, the second is CPU. Use lowercase and no spaces between fields.

```sh
./NoMercyRecompiled --megamix raw
./NoMercyRecompiled --revenge "$HOME/Downloads/WCW-nWo Revenge (USA).zip" --megamix nitro
./NoMercyRecompiled --megamix kane,ddp,raw
./NoMercyRecompiled --megamix tazz,kane,nitro
```

## Install entrance videos and themes

The three YouTube clips were unavailable to the build environment. This archive contains **no downloaded videos or themes**. The game never fetches media during play. Install the clips once and restart the game. The decoder needs `ffmpeg` on the game's PATH. Check in Desktop Mode first.

With permission to download the clips, a current `yt-dlp`, Python 3 and FFmpeg, run this command from the extracted folder. It requests the three supplied links and preserves existing files.

```sh
python3 media_import.py all --from-youtube
```

Alternatively, supply your local clips individually.

```sh
python3 media_import.py tazz --file "$HOME/Videos/Tazz.mp4"
python3 media_import.py kane --file "$HOME/Videos/Kane.mp4"
python3 media_import.py ddp --file "$HOME/Videos/DDP.mp4"
```

See [local media and reference links](../linux/megamix/media.md) for separate music, other formats, Steam profiles and fallback behaviour. Tazz and Kane keep the full-screen video window. DDP uses only the physical Nitro screen. If DDP is in RAW, his optional audio plays without a full-screen movie. Without clips, expect original game audio, including the underlying template's music for DDP. Nitro shows the static logo. Check the terminal for the external audio and video status before reporting a missing movie.

## What is separate

Run `./NoMercyRecompiled --config-dir` to locate the profile. It normally lives under `~/.config/NoMercyRecompiled/`. Settings, controls and installed mods are shared with the other Linux builds unless you set a separate `APP_FOLDER_PATH`. The two exhibition buttons use a private save folder for the entire process. Restart via **Start Game** to play with your regular save.

| Entry | Identifier or folder | Scope |
| --- | --- | --- |
| DDP | `0x57520001` | Host wrestler identity and participant-specific rendering, names, animations and action bindings |
| Nitro | `0x564e0001` | Host venue identity and private virtual file IDs `0x7000–0x70ff` |
| Kane fire columns | `0x50590001` | RAW stage and four ring posts |
| Tazz amber fountains | `0x50590002` | RAW stage |
| DDP stage and ring poses | `0x6d11`, `0x6d36` | Local donor motion reader during his entrance |
| Validated Revenge cartridge | `megamix/wcw.revenge.us.z64` | One locally stored 16 MiB big-endian copy |
| Optional clips | `megamix/media/` | Installed locally per profile |
| Exhibition saves | `saves/aki-megamix/` | Separate from the ordinary save and its CAW slots |

The import accepts one correctly sized USA image in a ZIP or a raw Z64, N64 or V64 file. A bad existing donor file is never overwritten. If import fails, check the folder above, move any invalid copy aside and reselect the ZIP. Leave the ordinary save folder alone.

## What the prototype currently does

- **Exhibitions.** The launcher passes host IDs into a separate singles match. The game still expects stock-width IDs, so the match builder constructs temporary records using valid stock rigs. The extra wrestler, arena and effects are accessible through the new route. They are not entries in the built-in roster, move editor or arena picker. Results, rematches and other menus can still refer to the underlying stock identity. Use a fresh launch for each exhibition.
- **[DDP](../linux/megamix/revenge.md).** The default outfit uses 20 donor model parts. The reader loads 366 motion files. For gameplay, 111 command bindings select compatible No Mercy moves locally for DDP. Of these, 96 match the attacker's Revenge pose data and 15 are variants. These are command counts, not unique moves. Of the other 46 decoded commands, one is a generic walk and 45 retain template fields, including 27 populated and 18 empty. The template is The Rock. His stock entry and all CAW slots remain separate. Abilities, AI, reactions, hit timing and damage still use the No Mercy engine. A fully independent paired-move library remains unfinished.
- **[Nitro](../linux/megamix/nitro.md).** The stage, screens, ring art, surface materials, lower crowd and branding come from Revenge. The layout adapts them to No Mercy's RAW collision, raised aisle, upper bowl and camera system. The 640×360 movie is drawn on the stage, including normal occlusion. Native-resolution video remains available if a texture upload misses the high-resolution match.
- **[Walks](../linux/megamix/walk.md).** Standard solo entrances on the RAW layout continue down the aisle, under the rope and into the ring. DDP uses his Revenge stage and ring poses. The shared slide includes Kane. Group entrances and other arena layouts keep their existing paths. Under heavy software rendering load some captures briefly lost the actor or ring. Check this on real hardware.
- **[Pyro](../linux/megamix/pyro.md).** New stage and ring effects use a world-space Vulkan pass. With RT enabled, lights also contribute to the scene with traced occlusion. The stock effect IDs and creator presets are unchanged.
- **[HUD](../linux/megamix/hud.md).** The original timing, geometry and spirit fills remain. Scalable artwork covers the timer, markers, metal plates, FIGHT! and GET IN!. Names follow the game-generated lettering. Restart with `NM_HUD_SCALE=0 ./NoMercyRecompiled` to compare the original sprites.

## Essential playtest

| Done | Check | Expected result |
| --- | --- | --- |
| ☐ | RAW with both clips installed | Each movie fills its cue with correct aspect ratio. The song continues through the walk. The crowd and impact sounds remain audible. No second theme underneath. |
| ☐ | Tazz on RAW | Two waves of amber sparks with smoke and light spill. The effect clears as he walks. Watch for a single-frame banner or missing wrestler on camera cuts. |
| ☐ | Kane on RAW | Stage fire, a continuous walk, slide and ring pose. His hands come down as all four posts fire once. Check the mat and ropes for flicker and misplaced light. |
| ☐ | Restart and skip at the movie, on the ramp and during a burst | Next entrant and bell work. No old clip, music, particles, lighting or stuck controls. |
| ☐ | DDP in Nitro | Correct outfit and both names on a Nitro plate. He makes the diamond gesture. Video remains behind him on the set and the logo returns afterwards. Kane does not trigger the new RAW pyro in Nitro. |
| ☐ | Play a match as DDP | Try front and rear grapples, a running grapple, grounded attacks, corner moves, an Irish whip, the front and corner specials, counters, pin and victory. Check for Rock-specific moves, wrong reactions or separated limbs. |
| ☐ | Reverse roles with `--megamix kane,ddp,raw` | You control Kane. CPU DDP gets his own model and moves. RAW has its regular crowd, branding and ropes. |
| ☐ | Nitro ringside | Walk around all four sides, climb the posts, whip into ropes and fight by the steps. Check feet, aprons, crowd and shadows while the camera pans. |
| ☐ | Normal launch, solo and tag | The Rock and CAWs are unchanged. Check four gauges, GET IN! calls, swaps, the special flash, timer rollovers, pause and restart. |
| ☐ | Repeat RAW at 60 + Off, 60 + 2X and RT off | Match time and music speed stay consistent. Compare frame times, model visibility and light stability. A 120 FPS target gives roughly 8.33 ms per display frame. |

For a useful report, include the card, graphics settings, whether local clips were installed, time in the entrance, and a short recording around the issue. An optional terminal log can help.

```sh
NM_HUD_LOG=1 NM_MEDIA_LOG=1 NM_NITRO_LOG=1 WCW_HFR_LOG=1 WCW_RT_LOG=1 \
  ./NoMercyRecompiled --megamix nitro > megamix.log 2>&1
```

## Developer checks

Build the Linux branch normally using No Mercy Rev 1. The build script stages checked hooks in a private build directory. Revenge is only required at runtime for exhibitions using its content. From a source checkout, use the following command to test valid and invalid cards, missing and invalid donors, preservation of the stock save, both player orders, action expansion and gameplay after skipping the entrances.

```sh
python3 -B linux/check_megamix.py "/path/to/No Mercy.zip" "/path/to/Revenge.zip"
```

Add `--full` to let each entrance run, or increase `--seconds` on slow systems. Use the linked implementation notes for standalone tests. Software Vulkan runs exercise the render paths. They cannot establish frame pacing, HDR accuracy or RT performance on an RTX graphics card.
