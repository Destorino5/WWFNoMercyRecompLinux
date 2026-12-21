# Entrance pyrotechnics

Run `./NoMercyRecompiled --megamix raw` for Tazz followed by Kane.
Kane's stage fire follows at about 12 seconds in each venue. Tazz walks
out after the central burst on the same timing as Nitro. Press N64 Z
to watch the entrance video. The stage and music keep running behind it.
Nitro's emitters follow its flat deck. The stage renderer follows the live
creator pattern, including on saved CAWs. [Test 6](../../docs/megamix-test-6.md)
lists the factory assignments and three temporary test wrestlers.

The first Kane group 0 dispatch starts the red house lighting.
The same cue drives the native colour channels across the subsequent
cuts. Preset glow flicker is suspended while Kane owns the house lights.
The post salute begins at tick 228. Once the flames finish, a
24-tick smooth fade restores neutral lighting before the camera fades
out. The lighting hook leaves the film, HUD, custom stage patterns and
stock pyro mode alone. Skipping clears the cue.

## Comparing the timing

- The default test lengthens the jet tails and the central burst. Kane's edit holds the stage script before its original group 0 command so that both its flash and sound stay together.
- `NM_PYRO_EXTENDED=0 ./NoMercyRecompiled --megamix raw` keeps the new effects and uses the shorter envelopes. Kane still waits for the music cue.
- `NM_PYRO_STOCK=1 ./NoMercyRecompiled --megamix raw` uses the game's original stage sprites and timing, without the new sound cues or extra post salute. This also disables the extended preview if both options are set.

## What runs when

The director in `registry.cpp` sends the wrestler, venue and phase to
`cue.cpp`. The Rev 1 script calls the stage group dispatcher at
`0x8010BAC8`. The hook listens for that call instead of starting the
effects when the wrestler appears. The game uses 30 animation ticks per
second in all presentation modes.

| Host ID | Effect | Game cue |
| --- | --- | --- |
| `0x50590001` | Kane, four flame columns | Profile `0x514`, phase 3 group 0 at tick 90. The extra ring burst follows the hand drop in phase 7 at tick 228. |
| `0x50590002` | Tazz, silent stage smoke | Profile `0x625`, phase 3 group 0 every 28 ticks from 15 through 295. |
| `0x50590003` | Tazz, centre explosion, expanding fire, sparks and smoke | Group 1 at tick 315. The prior short intro ended at 110 and skipped this command. |
| `0x50590004` | DDP, three white blasts and trailing smoke | Phase 5, frame 74 of Revenge motion `1D11`. One `0x410` explosion sound covers all three charges. |
| `0x50590007` | Dudley Boyz and ORIGINAL3 | Groups 0, 1 and 2 at 90, 110 and 130 ticks |
| `0x50590008` | Jericho white burst | Video 16 hex, tick 150 |
| `0x50590009` | ORIGINAL2 gold fan | Music 34 hex, tick 180 |
| `0x5059000A` | ORIGINAL7 silver fan | Music 39 hex, tick 300 |
| `0x5059000B` | Walkout haze | Close-up following Tazz's blast |
| `0x5059000C` | Dudley brothers' descending red flare | Phase 3 ticks 60–90. The last embers overlap the first charge. |

[Test 6.1](../../docs/megamix-test-6.1.md) adds the flare when D-Von or Buh Buh Ray has the Dudley stage pattern. The second clock tracks the descent. Both the visible flare and its moving RT light follow the same path to socket 0. The first clock stays inactive until the game issues group 0. Groups 0, 1 and 2 keep their original timing, positions and audio. Paul Bearer and created wrestlers keep the regular three groups. A skip clears both clocks.

Rev 1 resolves music and video selections into a live pattern at 80133C2C. The renderer replaces the stage sprites for the six recognised patterns. The existing creator options, IDs, save format and original game sounds remain in use. Jericho's video selects the white burst ahead of the music check. The optional stock comparison uses the original effects. DDP and Kane's post gesture retain their independent choreography.

The group and venue travel with the effect clocks. `pyro_emitters.hlsli` defines stage and aisle positions for each host set. On RAW the stage columns are at X ±160 and ±260, Y 160 and Z 2350. The blast is centred. On Nitro the sources sit on the flat deck. The close-up uses local coordinates. DDP's white charges and the post jets remain separate.

Tazz's first group starts a slowly growing bank. The subsequent pulses keep the existing timeline without restarting the clock or playing 0411. The native 0410 blast fires once. A bounded 16-sample ray march integrates animated 3D density along the view through the bank. A pressure front displaces the centre, raises a turbulent rim and leaves a second plume. The walkout shot has its own fading local volume. This is procedural smoke with an analytical impulse. It does not simulate collisions with stage geometry.

## Rendering and lighting

1. `pyro.h` validates effects and clocks. One atomic word carries the ID, ring and flat-deck flags, jet age and blast age to RT64. A clock can be inactive while the other one is still running. Each frame latches one snapshot and interpolates each age independently on the same rig. Skips clear both clocks.
2. `rt64_rsp.cpp.patch` preserves the supplied camera during a cue even at 30 Original with RT and interpolation off. `pyro_renderer.h` uses the same modified view, projection and viewport as RT64. RAW draws in layers with no useful depth buffer. Ring flames wait for 16 canvas triangles followed by the eight-triangle skirt, before the ropes, actors and HUD. No Mercy groups those triangles in eight pairs. Nitro uses four groups of four. Both shapes must match in full to keep the flames off crowd and barricade passes.
3. `pyro.hlsl` submits one volume for Tazz and adds 112 particles for the explosion. DDP uses three 112-instance groups in a single draw. Only active sockets emit on the larger stage rigs. The shader uses elapsed time, so interpolation and pauses do not run a second simulation.
4. `pyro_rt.hlsli` uses the same anchors. It restricts the new multi-charge rigs to the nearest two active sources per hit. Tazz's pre-blast smoke and walkout haze cast no pyro light. The raster path works without ray queries.
5. The RAW preset lights the stage and ring separately. Its outside darkening also affected a section of the aisle, especially visible during Kane's red entrance. During phases 6 and 7, `pyro_WcwRtTraceCS.hlsl.patch` bridges those light pools in a narrow band centred on the walk. Darkness fades back in at the edges of the aisle. The effect ends at entrance teardown and leaves the match preset intact.

## Water and overhead lights

Triple H’s bottle action drives the pour and spray on the stage and apron.
The renderer separates the pour from a cone of droplets and fine mist.
Each particle starts on the mouth trajectory at its emission tick, then
travels under gravity and drag. Aim forward on the stage and upwards on
the apron. Draw the latter after the canvas so the upper crowd layer
cannot cut off the plume. The house lights
cycle in the base game. With RT enabled, two moving coloured sources
also illuminate the water shots. DDP’s opener uses cool overhead sources
centred on the arena, independent of the ring fixtures.
Check both the stage and apron against the bottle, face and foreground
ropes. These effects do not change hit detection or consume equipment.

## Checks

- At 30 Original with interpolation and RT off, watch the smoke fill the stage. Listen for a single blast, check the cleared centre and follow the residual haze into the walkout.
- Check Kane's stage burst and ring finale separately. Look for four post jets on the downward hand motion, one ignition sound, and clear foreground ropes and actors.
- Repeat at 60 Smooth with 2× interpolation and RT on Steady. Check for a double flash, missing subframes, clipping or light persisting through a cut. Compare the middle of Kane's walk with the top of the ramp and with RT off. Check both widescreen and 4:3.
- Skip before a volley, during the explosion, on the walk and at the post burst. No particles, sounds or aisle lighting should restart on the next entrance or in the match. Check that the lighting resets between entrants on Nitro.
- Compare the default, shorter and stock modes with the same graphics profile. The host tests in `pyro_test.cpp` cover registration, expiry, overlapping clocks, interpolation, projection selection and walk light state. `cue_test.cpp` checks script dispatch, gating and added sound counts.

To exercise the script hooks without a ROM or a GPU, run the following
from the repository root after the submodules are available.

```bash
c++ -std=c++20 -O2 -Wall -Wextra -Werror -Ilinux \
    -isystem lib/N64ModernRuntime/N64Recomp/include \
    linux/megamix/cue.cpp linux/megamix/cue_test.cpp -o /tmp/nm-cue-test
/tmp/nm-cue-test
NM_PYRO_EXTENDED=0 /tmp/nm-cue-test
NM_PYRO_STOCK=1 /tmp/nm-cue-test
```

## Test 2 observations

In headless Vulkan captures at 30 Original with RT off, the fountains ran
under the stage screen, the centre burst expanded into smoke, and Kane's
four post jets followed the hand drop. The centre blast remained visible
with a moving test pattern on the screen. On Mesa's software driver some
captures missed an entire foreground layer, including frames outside
the effects. Recheck that separately on hardware.

For the lighting comparison, a local diagnostic advanced the entrance to
selected poses and held the salute. With Balanced RT and Steady updates,
switching only the walk-light flag restored the red light on Kane in the
middle of the aisle. The stage glow still fades with distance. The ring
jets illuminated the mat at the sampled poses. This verifies placement and
light response at those poses. A continuous 60/120 FPS hardware pass is
still needed to assess frame pacing and skips.
