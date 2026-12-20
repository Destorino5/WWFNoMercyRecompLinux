# AKI Megamix Test 2 for Linux

Two singles exhibitions exercise entrance presentation and the first donor import. You can keep the profile from Test 1. The normal game, its wrestler slots and its CAWs remain separate from the exhibition save. The controls, settings, mods, local cartridges and clips are shared across builds using that profile.

## Quick start

1. Extract the whole archive to a **new folder**. Keep Test 1 for comparison. On Bazzite, launch `NoMercyRecompiled` in Desktop Mode without `--start`. Use **Load ROM** to set up your own No Mercy USA Rev 1 if needed.
2. Select **60 (Smooth)**, **Interpolation Off**, RT **Off** first. Keep Auto resolution, fullscreen and no supersampling. Leave HDR off for the comparison. Restart the launcher after any HDR change.
3. Choose **RAW / Tazz vs Kane**. Let both entrances play. Start again and choose **Nitro / DDP vs Kane**. If prompted, select your WCW/nWo Revenge USA ZIP or cartridge. Neither cartridge is included.
4. To test 120, change interpolation to **2X** on a 120 Hz or faster display. Repeat with **Steady** RT. Leave the other settings alone. Compare the walk speed, the hand drop and the ring timer with the first run.
5. Use **Start Game** in a new process for ordinary No Mercy. If a demo launches, switch off the Quick Match testing mod.

From the extracted game directory you can also run these individually.

```sh
./NoMercyRecompiled --megamix raw
./NoMercyRecompiled --megamix nitro
./NoMercyRecompiled --megamix kane,tazz,raw
./NoMercyRecompiled --megamix kane,ddp,raw
./NoMercyRecompiled --config-dir
```

The usual profile is `~/.config/NoMercyRecompiled/`. The last command prints the exact location. A custom `APP_FOLDER_PATH` changes it. The exhibition save lives in `saves/aki-megamix/`. The donor stays in `megamix/wcw.revenge.us.z64`. Selecting a different directory for Test 2 does not require a fresh profile.

## Local media

There are no bundled movies or downloaded themes. Already installed Test 1 clips can stay in place, including DDP’s video. Only its audio is decoded for DDP. Use local FFmpeg and the matching profile for RAW movies. See [media setup](../linux/megamix/media.md) for filename rules, optional separate music, logging and fallback behaviour.

```sh
python3 media_import.py tazz --file "$HOME/Videos/Tazz.mp4"
python3 media_import.py kane --file "$HOME/Videos/Kane.mp4"
python3 media_import.py ddp --file "$HOME/Videos/DDP.mp4"
```

Without local media, expect RAW’s original sign, stock video window and game audio. DDP retains the underlying host theme without his local music. If the source recording itself contains crowd sounds they will still be audible. A separate clean audio file can replace that soundtrack.

## What changed and what to check

| Test | Expected result |
| --- | --- |
| RAW opening | The Titantron replaces the RAW logo with the installed moving clip. The side panels and truss remain. Four amber fountains fire on the original marks. Watch for Tazz’s large centre explosion and a single boom near the end of the opening shot, before the full-screen video. |
| Kane on RAW | Look for four stage columns before the full-screen movie, then the movie on the physical screen where visible. Listen for ignition. Watch his face and chest from the stage to the apron with Steady RT. When his arms drop in the ring, all four posts should light together with one fire sound. |
| Aisle and slide | Watch the crowd at each cut, the wrestler’s feet and height on entry and the first step after the slide. Check for a one-frame jump, double image, missing foreground or objects between the camera and the wrestler. |
| Nitro opening | Keep the ring in view during the first six seconds. Steps and desk should no longer pop into the sweep. Both wrestlers get the static Nitro set. Neither gets a movie, even with installed clips. |
| DDP on Nitro | Check a level walk from the towers, one nameplate, the diamond, the run, slide, raised fist and in-ring diamond. Listen for the regular crowd during the stage pose. No manager, extra smoke or DDP pyro in this solo version. |
| DDP in the ring | Inspect his collar in profile, then his back in a lock-up, a knockdown, on the mat and during a grapple. Try the same as P2 with `--megamix kane,ddp,raw`. Check input and finishers after the bell. |
| Skipping | In separate runs skip during the opening, movie, run, slide and arm drop. Check for stuck audio, stray flames, old movies, wrong lighting or a broken match start. Restart with a stock match and check your usual saves. |
| Timing | Compare 30 + Off, 60 + Off and 60 + 2X. Compare the moving wrestler, camera and timer. Prerecorded video, 2D elements and simulation retain their own source timing. Record the venue, player order, mode, RT setting and timestamp if something goes wrong. |

For shorter previews, use `NM_PYRO_EXTENDED=0 ./NoMercyRecompiled --megamix raw`. To compare with the original stage sprites and remove the extra post effect for one run, use `NM_PYRO_STOCK=1 ./NoMercyRecompiled --megamix raw`.

## Implementation and limits

- [Pyro and sound](../linux/megamix/pyro.md) now follow the game’s effect dispatch. Test 1 shortened Tazz’s 345-tick intro to 110, before the blast at tick 315. The preview now holds Tazz’s shot for 375 ticks and Kane’s for 170. The blast has its own host ID, `0x50590003`. Stock flash and sound events run once per game update. The new jet and ring cues use the game’s sound bank.
- [Walk and poses](../linux/megamix/walk.md) use the original 30 Hz clock. DDP’s two imported pose IDs have no host sound-event table. Looking them up as stock entries read unrelated data, including an unintended crowd sample. The guard now excludes just those motions. The camera stays inside the barricades, and the first walk after the slide uses the same mat height as the pose it blends from.
- [Nitro](../linux/megamix/nitro.md) has an adjusted opening camera, a level set and aisle, and neutral stage lighting for DDP. The camera change keeps the stairs and desk outside the troublesome edge of the opening sweep. They remain interactive during the match. The host collision and backstage routing are unchanged. Check them separately if you leave the ring.
- [DDP](../linux/megamix/revenge.md) has matching parent links, solve order and all 20 pivot positions across the two cartridges. The importer corrects the neck and hair attachments and shares lighting across back seams. A general skeleton converter remains future work. The gameplay mapping is unchanged, with 111 assigned commands, including 15 variants, and gaps still using the host template.
- The [HUD](../linux/megamix/hud.md) is unchanged. The next step is to draw the original plate shapes and bar fills at output resolution, redraw the name and clock glyphs and keep stock positioning, values, timing and tag prompts. The [roadmap](aki-megamix-roadmap.md) separates the graphics pilot from live switching.

### Checking Smooth entrances

The US Rev 1 entrance overlay submits graphics through a different pair of tasks from the match. The build hook at `800DA680` takes an extra pose sample on solo Megamix stage, aisle and ring shots. The renderer solves the joints, projects the scene, submits it and restores the game’s original pose. Both draws see the same colour values, since the graphics worker flips the colour bank after each draw. Cuts reset pose history. The opening shot, 3D menus and ordinary entrances still use RT64 presentation smoothing.

This is the same kind of extra pose used in Smooth matches. It preserves the 30 Hz game clock. Interpolation Off disables additional RT64 frames on top of these draws. With 2X the target is 120 FPS. Late frames and cuts can reduce that rate. Music, AI, input, particles and the entrance timer must never advance twice.

For a local regression check from the source tree, run the following command with both private images. Use a longer timeout on a software GPU.

```sh
python3 linux/check_megamix.py "/path/to/NoMercy.zip" "/path/to/Revenge.zip" --full --only nitro --seconds 180
```

The test uses a disposable profile and forces the extra samples even on missed deadlines. It checks that intermediate pose fingerprints differ from both neighbours. It cannot measure hardware frame pacing. For a normal run, `NM_NATIVE_60_LOG=1` prints the phase, submission marker (1 extra, 2 single) and the intermediate and current pose fingerprints.

### What the local tests covered

Headless software Vulkan rendered both Nitro entrances in Smooth + 2X. During DDP's aisle and slide, all 176 additional poses differed from both neighbours. The four gameplay modes matched the original game state over the compared updates. The RT test dispatched Vulkan ray queries, then confirmed the raster override. A moving test pattern exercised the RAW wall, full-screen playback and a conflicting texture pack. Sound checks used game event traces and the dummy audio output.

A separate 30 + Off capture found that a repeated display request could show the next backdrop before the wrestler and ring had been drawn. A guard holds the last completed image for that request during entrances. The control had 53 incomplete images in 2,321 presentations. The guarded run had none in 1,766 presentations, though Kane’s lower third briefly disappeared for one frame as the camera switched to the aisle. The guard is specific to 30 + Off and does not cover regular matches. Watch cuts at 60 and 120 too. Sustained performance, audio balance and your own media still need a hardware pass.
