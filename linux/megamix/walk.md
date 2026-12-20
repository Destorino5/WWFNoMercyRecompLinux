# Entrances on RAW and Nitro

The US Rev 1 entrance overlay still owns player order, match setup, music,
input, fades, and the return to the match. `walk_patch.py` adds calls to
generated C during a local build. It never edits the cartridge or the save.
`walk.cpp` measures time in the game's 30 Hz updates. An extra display pass
at 60 or 120 Hz does not advance the sequence or restart media.

| Event phase | Presentation |
| --- | --- |
| 3 | Arena establishing shot. Tazz and DDP use at most 110 ticks before transition. |
| 4 | Original full-screen video window for Kane and Tazz. DDP goes directly to its completion tick, leaving video to the in-world display. |
| 5 | Local stage. DDP stops to perform his first imported animation. |
| 6 | Loaded arena, ramp, aisle, slide under the rope, walk to centre. |
| 7 | Ring pose. Kane drops his arms near tick 228. |
| 0 | Clear the outgoing player's effects and media. |

The short original stage ends in its own coordinate system. The cut to the
arena puts the same actor on its corresponding ramp. The camera tracks the
actor down the ramp and switches to the ring view at the apron. The existing
floor-to-ring slide (0x2E4D) supplies the rise onto the mat and forward travel.
The last few steps pick up from the end of that movement. The stock nameplate
finishes its display before the long aisle shot. Start and A/B still go through
the original skip handler.

The extension applies to individual entrances on the RAW layout, including
the new Nitro venue using that layout. It leaves other venue layouts, group
entrances and routes without the standard solo walk state alone. There is no
entrance simulation for match types that suppress the entrance overlay.
The slide is shared, including Kane. His signature over-the-top-rope entry
would need its own authored transition. He uses his original long in-ring
pose (0x43E4) for the corner effect. Tazz uses 0x442E. Other solo walkers
reuse an observed taunt if available, otherwise a short stance.

## DDP motion path

The two independent motion IDs 0x6D11 and 0x6D36 resolve to the local Revenge
reader's 0x1D11 stage and 0x1D36 ring files. Their 147 and 126 ticks include
intermediate poses evaluated by the stock decoder. The hooks supply header
fields and the next 98-byte keyframe to the existing per-actor buffer after
draining any pending cartridge read. These IDs have no entries in the original
motion directory or save data. No match hit data is looked up for either ID.
The two sets of keyframes are also present unchanged in the USA Rev 1 data
under 0x4310 and 0x432E, with different header tags. The POC reads Revenge
directly to exercise the new loading path.

## Verification

Run the standalone checks from the repository root with submodules available.

```sh
c++ -std=c++20 -Ilinux -Ilib/N64ModernRuntime/N64Recomp/include \
  linux/megamix/walk.cpp linux/megamix/walk_test.cpp -o /tmp/nm-walk-test
/tmp/nm-walk-test
```

The test uses synthetic animation bytes and a mock game context. Follow it
with these checks on a real build.

- Run RAW with Tazz and Kane in each player order. Check the two full-screen
  videos, walking speed on the incline, one nameplate per entrant, rope
  clearance, foot contact and the camera cuts. Look for a single burst at
  the end of Kane's arm drop.
- Run Nitro with DDP. Check that no borrowed full-screen video appears, that
  he stops to taunt on stage and that his second animation plays in the ring.
- Skip separately during video, stage, ramp, slide and ring pose. Verify the
  next entrant or match starts, music and effects clear, and players regain
  control. Repeat at 30, 60 and 120 Hz presentation.
- Exercise a standard solo RAW exhibition and a different venue, plus a
  manager or team entrance. Return to the menu, start another match and
  check that the camera and entrance actor have reset.
