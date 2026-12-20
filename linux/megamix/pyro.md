# RAW entrance pyrotechnics

The host effect registry lives in `pyro.h`. It gives each effect a stable
32-bit ID in the `PY` namespace. The IDs stay on the host. This leaves all
stock pyrotechnic commands, creator options and save fields intact. These
entries are currently selected by the entrance director. Exposing the new
IDs in the in-game creator would require a separate editor and a save
extension that can represent 32-bit IDs.

| ID | Selected for | Cues |
| --- | --- | --- |
| `0x50590001` | Kane | Staggered inner and outer stage flames, then four simultaneous post jets during the ring finale |
| `0x50590002` | Tazz | Two waves of outward amber fountains with sparks and drifting smoke |

## How a cue reaches Vulkan

1. `nm_megamix_entrance` in `registry.cpp` maps the actual wrestler, venue and animation phase to an ID and elapsed seconds. It explicitly excludes the Nitro override, even if that venue uses RAW as its base. Phase 5 uses stage coordinates. Only Kane can request ring coordinates in phase 7. All other phases and entrance teardown clear the cue.
2. `setCue` rejects unknown IDs, unsupported rigs, other venues, negative or invalid times and expired effects. One atomic word carries ID, coordinate space and time between threads. RT64 latches that word for the whole colour-buffer run and only blends timestamps across consecutive samples of the same rig. A skipped entrance has no separately running particle timer.
3. `rt64_rsp.cpp.patch` keeps the supplied camera during the cue when both RT and interpolation are off. The game normally supplies already transformed geometry. RT64 needs the real camera to place sources in world space.
4. `pyro_renderer.h` uses the same modified view, projection and viewport as RT64. RAW draws its layers in order without a useful depth buffer. The stage pass draws after the background. At the ring it waits for the eight canvas panels and skirt, after the barricade, before the actors, ropes and overlays. A missing matching layer suppresses that draw. An arena or geometry replacement may need a new layer matcher.
5. `pyro.hlsl` emits 320 procedural instances in one draw. The shader evaluates births, drag, gravity, cooling and expanding smoke directly from the animation time. Premultiplied smoke and additive light preserve the target alpha. Pipelines are cached by colour format and sample count until renderer teardown.
6. `pyro_emitters.hlsli` is shared by both passes. In RT mode `pyro_rt.hlsli` traces from visible surfaces toward each active source through the existing Vulkan acceleration structure, including the texture cutout test. The light follows the same pressure envelope as each jet. The extra queries are bounded by light range, surface orientation, the short ignition window and four sources. The shader receives the live rig and clock through two existing padding floats, preserving the four user glow slots. There is no extra RT pass on the raster path.

## Extending and checking the effect

Reserve a new unique ID in `effects`, assign its supported stage or ring rigs in
`Cue::rig`, then add the corresponding sources, stagger and pressure in
`pyro_emitters.hlsli`. Keep the host and shader rig numbers in sync. Add a
binding in the entrance director and a registry test in `pyro_test.cpp`.
The existing Linux CMake path builds DXC shaders and includes the host tests
in `rt64_wcw_tests`. No generated headers or binary game data belong in Git.

- Start `--megamix raw` with 30 Original, interpolation Off and RT Off. Check that Tazz's fountains fan out on both sides, followed by rising smoke. Watch the nameplate, truss edges and actor during camera movement.
- Check Kane's stage burst and ring finale. The jets should stay attached as the camera moves. Foreground ropes, wrestlers and HUD graphics should be readable. No isolated strip of barricade should cross the middle of a jet.
- Repeat with RT on and Steady updates. Look for warm spill on nearby surfaces that fades with the jet. Smoke and sparks can remain after illumination subsides. Occlusion is limited to the geometry in the current RT scene. Smoke is translucent raster geometry, with no volumetric RT scattering.
- Repeat at 60 Smooth with 2× interpolation. Check for a double flash, a flicker between subframes, clipped jets and lingering light. Compare with interpolation off for timing. Check a wide viewport and 4:3.
- Skip early, during ignition and during the walk. No smoke or lighting should remain during the next entrance or match. Check another arena, the Nitro card, and a different wrestler in RAW for accidental activation.

## Prototype verification

The four host tests cover effect IDs and venue restrictions, clearing expired
or invalid cues, suppressing duplicate draws, and interpolation across cuts.
The three changed shader entry points compiled to SPIR-V. Headless Vulkan
runs on Mesa's software driver showed the timed Tazz fountains with RT,
the original frame-rate path with RT off, and Kane's post burst as his
hands came down. A separate fixed-time ring test showed warm illumination
on the mat and no Vulkan validation errors. The final stage adjustment
moved the outer nozzles inward for 4:3. Check that framing and the widened
ring shot on a physical GPU. These captures do not establish a hardware
frame-rate budget.
