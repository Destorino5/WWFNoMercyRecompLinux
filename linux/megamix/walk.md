# Megamix entrances

The US Rev 1 entrance overlay still owns player order, match setup, music,
input, fades, and the return to the match. `walk_patch.py` adds calls to
generated C during a local build. It never edits the cartridge or the save.
`walk.cpp` measures time in the game's 30 Hz updates. An extra display pass
at 60 or 120 Hz does not advance the sequence or restart media.

| Event phase | Presentation |
| --- | --- |
| 3 | Arena establishing shot. Nitro uses a high, centred view of the ring except for Kane and Tazz, who need the stage in shot. DDP's establishing shot lasts at most 110 ticks. |
| 4 | Tazz keeps the normal RAW video window. Kane skips this phase after a local edit in phase 3. Nitro skips this window for every entrant. DDP skips the borrowed video on all cards. |
| 5 | Local stage. On Nitro, DDP emerges from the towers, walks toward the camera and makes the diamond sign. |
| 6 | Loaded arena, RAW ramp or level Nitro aisle, slide under the rope, walk to centre. |
| 7 | Ring pose. Kane drops his arms near tick 228. |
| 0 | Clear the outgoing player's effects and media. |

The Tazz RAW profile needs the original 345 ticks so its blast at tick 315
can fire. Test 2 adds 30 ticks to that shot and 45 to Kane's 125-tick shot
to inspect the effects. Set `NM_PYRO_EXTENDED=0` to keep the original lengths.
Start and A/B still go through the original skip handler.

With a playable local Kane track, hold the RAW script just before tick 90
until the heard audio reaches tick 360 (12 seconds). The audible clock
subtracts queued audio. The full-screen video runs from ticks 60 to 239
and the Titantron keeps its original clock. Without usable local media
Kane follows the original shot order. The hold releases even if audio stalls.

Kane's 0x4468 travels three units per tick on RAW. Tazz's faster 0x4471
travels 4.8 units per tick. The floor follows the four cross-sections of 0x576. A bounded
height adjustment uses the previous pose's ankle tracks 8 and 15 and
fades out at the apron. Only the actor receives the vertical correction.
The camera follows the ramp. Discrete phase, slide and ring pose cuts
invalidate half-pose history and mark the next renderer camera change.

The camera stays within 72 units of the aisle centre instead of cutting
through the crowd at x=385. It rises over the ropes as the wrestler reaches
the apron. The floor-to-ring slide (0x2E4D) supplies the 90-unit rise onto
the mat and about 210 units of forward travel. On the first five walking
ticks the native decoder (0x80012F48, weights at 0x80047FF8) blends the
previous pose into the incoming pose. It saves the blended height each
tick. The slide's cached joint heights are relative to the floor,
so we subtract the 90-unit mat height once across all 19 tracks and
start walking on the mat.
Previously the base rose while the pose still included the climb, lifting
the feet a second time.

Individual entrances on the RAW layout, including Nitro, use the extended
walk. DDP, Kane and Tazz also follow it on other stages. At venues without
video walls the original stage cue timing is retained for comparison.
Group entrances keep the game's original choreography. There is no
entrance simulation for match types that suppress the entrance overlay.
The slide is shared, including Kane. His signature over-the-top-rope entry
would need its own authored transition. He uses his original long in-ring
pose (0x43E4) for the corner effect. Tazz uses 0x442E. Other solo walkers
reuse an observed taunt if available, otherwise a short stance.

## Stage camera cut

On RAW the stage and arena solve the camera in different coordinate systems. On the first arena frame the three native screen-layer nodes can still carry the old translation. After `800E2388` the solo walk refreshes their positions from the new camera before culling. A parent check protects other uses of these nodes. The game keeps control of the nameplate’s animation. DDP’s Nitro title finishes before his run.

The first pose after a cut has no interpolation history. The worker keeps the solo entrance layers together even when that pose takes two retraces. This prevents an intermediate display list appearing by itself between complete frames. Group choreography and gameplay room changes are independent of this setting.

## DDP motion path

The Nitro entrance uses the close-up truss set in the stage room and
a distant set in the arena. The runner adds 2,300 to local z across
the cut. The walk and fight floors are described in [nitro.md](nitro.md).
DDP starts
at z=146, walks 200 ticks at 4 units per tick, poses for 147 ticks and
starts the run on the next tick. The stock nameplate
finishes during the pose. The transition to arena space at z=1646 leaves
exactly six 18-tick running cycles at 12 units per tick to the apron at
z=350. No Mercy's 0x4473 running sequence matches the keyframes of Revenge
0xE6E and No Mercy 0x2E3F. The latter uses this speed at 0x8010F100.
The final shot moves inside the ropes for the raised fist and diamond.
The staging follows DDP's movements in the supplied Revenge recording.
This solo entrance omits the accompanying manager. The current pyro adds smoke and flashes.
The level aisle affects presentation only. Match collision and backstage
routes still use the original layout.

DDP's three charges use frame 74 of the stage motion, whether the pose
follows the longer Nitro approach or the shorter walk on the other sets.
The rendered pose and the effect use the same frame calculation. Sound
is triggered once on the simulation thread.

The two independent motion IDs 0x6D11 and 0x6D36 resolve to the local Revenge
reader's 0x1D11 stage and 0x1D36 ring files. Their 147 and 126 ticks include
intermediate poses evaluated by the stock decoder. The hooks supply header
fields and the next 98-byte keyframe to the existing per-actor buffer after
draining any pending cartridge read. These IDs have no entries in the original
motion directory or save data. The action and audio lookups at 0x80011BD8
and 0x80011D30 explicitly skip these IDs. Otherwise the game can read past
the native motion event table and interpret unrelated data as sounds.
In the Nitro test, frame 96 of 0x6D11 picked up a spurious 0x51 event
(crowd sample 0x50). The guard keeps the normal 0x57 ambience running.
The two sets of keyframes are also present unchanged in the USA Rev 1 data
under 0x4310 and 0x432E, with different header tags. The POC reads Revenge
directly to exercise the new loading path.

## Championship handoff

Rebellion runs the entrance inside the story overlay. At 0x8010E9C0 the
dispatcher returns from the entrance to the story. Release the walk, camera,
audio and cues there before 0x8010D29C can assign the next role. The saved
chapter supplies its own participant list even before any match has loaded.

The previous actor's decoder can still request a key from the outgoing pose.
The action resolver checks who may select a clip. The reader services an
already selected private clip independently of whether the walk is still
active. This covers header reads, sequential playback (0x80012A8C and
0x80012B24) and the direct frame seek at 0x80012994. Passing 0x6D11 to
the stock file lookup at 0x80003BD0 leaves it spinning in 0x80003BEC.

A seek drains outstanding cartridge DMA, resets effects on a clip change
and invalidates the last decoded frame. It copies the preceding even key
into the current buffer of the requested actor, clamped to the available
source keys. The native decoder still evaluates the intermediate pose.
Ordinary actions retain their original lookup, effects and cache paths.
The scene script, its white flash and the story save format are unchanged.

## Verification

Run the standalone checks from the repository root with submodules available.

```sh
c++ -std=c++20 -Ilinux -Ilib/N64ModernRuntime/N64Recomp/include \
  linux/megamix/walk.cpp linux/megamix/walk_test.cpp -o /tmp/nm-walk-test
/tmp/nm-walk-test
NM_PYRO_EXTENDED=0 /tmp/nm-walk-test
NM_PYRO_STOCK=1 /tmp/nm-walk-test
```

The standalone test uses synthetic animation bytes and a mock game context.
In a headless Nitro run with both cartridges, DDP and Kane both reached
phases 3 through 7. The world-space root height at each slide handoff
progressed through 179, 181, 182.2, 182.8 and 184 units. Check the feet
as well as the root because the limbs carry separate translations.

Follow up on a real display.

- Run RAW with Tazz and Kane in each player order. Check the two full-screen
  videos, walking speed on the incline, one nameplate per entrant, rope
  clearance, foot contact and the camera cuts. Look for a single burst at
  the end of Kane's arm drop.
- Run Nitro with DDP. Check the steps and desk during the opening pan. Confirm
  neither entrant shows a video. Watch for a single lower third, a level
  approach, diamond, run and slide, then a second pose inside the ropes.
  Listen for normal crowd audio through both poses.
- Skip separately during video, stage, ramp, slide and ring pose. Verify the
  next entrant or match starts, music and effects clear, and players regain
  control. Repeat at 30, 60 and 120 Hz presentation.
- Exercise a standard solo RAW exhibition and a different venue, plus a
  manager or team entrance. Return to the menu, start another match and
  check that the camera and entrance actor have reset.
