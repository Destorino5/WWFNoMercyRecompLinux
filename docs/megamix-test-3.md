# AKI Megamix Test 3 for Linux

This test targets uneven motion in entrances and matches with **60 (Smooth)** and **Interpolation Off**. The pyro effects, music, Titantron settings and move bindings are unchanged. Test 3 also lines up the two parts of DDP’s shirt.

## First run

Extract the entire archive into its own directory. Launch `NoMercyRecompiled` and use the same profile and media as Test 2. Your existing saves and graphics settings can stay in place. See the [setup guide](megamix-test-2.md) for ROM selection, local movies and the exhibition save.

Keep Auto resolution, fullscreen, no supersampling and the same HDR setting across comparisons. Start at 60 (Smooth), Interpolation Off and RT Off. Leave the frame rate at 60 while checking RT. The timer and input should still run at normal speed.

## Checklist

1. **RAW, Tazz vs Kane.** Let both entrances play. Watch the stage, each walk, the slide under the ropes and Kane’s hand drop. Check that the flashes, sound and all four corner jets stay together. Look for a momentary empty ring or a missing nameplate.
2. **RAW gameplay.** Play for at least 30 seconds. Try a grapple, run the ropes and pause and resume. The HUD, crowd and wrestlers should stay visible. Watch the first few seconds after a camera cut or pause for a lasting drop in smoothness.
3. **Repeat RAW with Steady RT.** Check the same moves and the ring shadows. Then try skipping the entrances. A slowdown that persists only after watching the entrances is useful to report.
4. **Nitro, DDP vs Kane.** Check DDP’s shirt as his hands meet above his head, around 13 seconds in the reference clip. Look at the sides of the diamond when his torso stretches. Check the walk and a grapple from behind as well.
5. **Optional regression checks.** Try 60 with 2X on a fast display, then 30 with interpolation Off. Look for a double image, missing tag HUD, flicker, or a change in match speed.

## Comparing builds

For a short log on the same machine, run this from the extracted directory. Quit normally when the issue occurs. Log output includes the effective rate and a renderer summary about once a second. The log can contain local paths.

```sh
WCW_HFR_LOG=1 ./NoMercyRecompiled --megamix raw >raw-timing.log 2>&1
```

If a particular layer disappears, repeat with `NM_SPLIT_DRAWS=1` to use the previous separate submissions. This switch leaves the corrected entrance wait and late-frame recovery in place. It makes no permanent profile change.

From source, the following command measures an isolated RAW match using original internal resolution. It skips the entrances, excludes the first two seconds of play and reports game ticks, extra poses, scene draws and renderer presents separately. Use the same window, renderer and test duration to compare binaries.

```sh
python3 linux/check_megamix.py "/path/to/NoMercy.zip" "/path/to/Revenge.zip" \
    --binary "/path/to/NoMercyRecompiled" --only raw --measure --seconds 31
```

Add `--full` and increase the duration to include both entrances. Without `--measure`, the full correctness test uses 2X and forces extra poses to exercise every available sample. Forced draws on a slow renderer can slow the simulation and are unsuitable for benchmarking.

### Local comparison

The packaged executables ran consecutively on the same headless Vulkan software renderer at 424×240. Both runs used raster lighting, Smooth and interpolation Off. Each covered approximately 20 seconds of timed RAW gameplay. The last column averages 19 renderer reports per build.

| Build | Game ticks/s | Extra poses / ticks | Scene draws/s | Presents/s |
| --- | ---: | ---: | ---: | ---: |
| Test 2 | 28.79 | 6 / 576 | 29.09 | 29.11 |
| Test 3 | 29.96 | 580 / 600 | 58.91 | 58.86 |

These figures measure this software renderer. Hardware frame pacing at 1440p, Ultra RT and 120 FPS still needs a separate check. A display capture can also duplicate frames independently of the game.

## Implementation notes

- No Mercy sends an empty task at `800DA500` between solo entrance updates. Its wait counts towards the next draw. The old two-retrace wait plus one for the extra pose cost three retraces per update. The worker now remembers the final list of a single-retrace introduction and allows one retrace for its following wait. Other empty tasks keep their normal interval.
- The graphics worker already knows which display list finishes a pose. For recognised single-retrace match and entrance tasks, `nm_layer_sync` marks the unused word of each intermediate full sync. RT64 closes the current draw call and sends the normal completion interrupt after interpreting each list. The final sync submits the collected layers in order. A typical RAW match pose previously took five separate workload submissions. Menus, unknown tasks, two-retrace draws and final syncs keep the standard path.
- When a single draw takes the full 30 Hz interval, a missed deadline could keep suppressing the intermediate pose indefinitely. The scheduler now discards stale deadlines after a long stall or four consecutive misses. It still allows a late sample to drop. It never adds another simulation update.
- The [Revenge importer](../linux/megamix/revenge.md) matches the four front texture coordinates across the two pages of DDP’s shirt. The donor’s geometry, printed detail and skeleton are unchanged.

The [roadmap](aki-megamix-roadmap.md) and [previous playtest](megamix-test-2.md) describe remaining limitations and longer-term plans.
