# AKI Megamix roadmap

The aim is a single wrestling game with a six-game roster, interchangeable arenas and a graphics switch you can press during a match. Keep No Mercy's controls and timing as the reference. A player who changes graphics during a grapple should see the same hold, at the same point in the animation, with the same result.

The 30, 60 and 120 FPS options are on main. [Megamix Test 4](megamix-test-4.md) adds a singles Exhibition picker and a launcher media library to the experimental branch. Classic graphics remain the baseline.

## Playtest schedule

| Build | Scope | Acceptance checks |
| --- | --- | --- |
| Test 4 | Select DDP in **WCW 1998 1** and choose Nitro. Assign entrance video and music by edition. | Face The Rock on RAW and Nitro in both orders. Check names, moves, entrances, rematches, original saves, both Jericho mappings and frame rate after restart. |
| Test 5 | Import the paired Revenge Diamond Cutter as an independent action. Add in-game button prompts for Steam Controller and Xbox. | Compare attack and fall, contact frame, impact, reversals, recovery and transition to a pin against the donor. Check controller diagrams and prompts after remapping, reconnecting and changing player slots. Exercise Steam Input's Gamepad layout and direct Xbox input. When Steam exposes an Xbox-style pad, provide a manual device-family choice. |
| Test 6 | Modernise every distinct No Mercy entrance pyro preset before adding more wrestlers. Retain the original effects and IDs. | Enumerate the cartridge's preset and roster assignments, including alternate attires. Ship a checklist naming every wrestler to test and a creator setup for unused presets. Check sound and ignition against the original, RT off and on, skips, repeats and 60/120 pacing. |
| Test 7 onward | Expand the playable Revenge roster in batches. Start with a second edition of a WWF wrestler and check independent media. | Preserve WCW 1998 1, allow more numbered stables and reserve separate nWo and Raven groups. Verify Chris Jericho (WCW 1998) and Chris Jericho (WWF 2000) together before scaling up. |

After the initial prompt tests, verify Nintendo and PlayStation layouts on real hardware, including swapped face-button positions, their own symbols, keyboard transitions and mixed local controllers. Each prompt should resolve the active player's actual binding.

## Longer-term engineering plan

These work areas can span several test builds. The numbers below refer to work areas.

| Step | What to build | What proves it works |
| --- | --- | --- |
| 1. Finish the first two matches | Compare DDP against Revenge, reconcile move variants, tune the entrance cameras, lighting and arena. Record repeatable matches with and without RT. | DDP and his opponent can trade places. No stock name, signature, video or ring branding bleeds through. Stock saves and creator slots stay identical. |
| 2. Add a real roster and venue picker | Put the catalogue in the host and build a paginated selection screen. Allow the same DDP to face any stock wrestler in any supported arena. Add wrestler preview, attire, teams and saved favourites. | DDP vs The Rock in RAW and the reverse in Nitro. Then a four-player match with both and two CAWs. Reorder the catalogue, restart and replay both matches. |
| 3. Make move imports independent | Give each source action its own record, including both actors' tracks, timing, damage, spirit, reversals, counters, rope breaks, pin transitions and sound cues. Translate one complete DDP finisher first. | Play a front and a turnbuckle Diamond Cutter against a range of body sizes. Compare contact, landing, counter window and recovery against the donor. Test the CPU, a save/reload and a CAW using the move. |
| 4A. Select a graphics style before loading | Author an original GameCube-style DDP, a second wrestler, ropes, mat and a small arena kit. Choose Classic or GameCube in the launcher. Load one set per match and fall back per missing asset. | Compare the same recorded match in both styles. Verify silhouettes, contact, poses, shadows, entrances, frame times and memory at 1440p. Match time, input and results must be identical. |
| 5. Finish one donor | Expand from DDP and Nitro to the complete Revenge roster and venues. Automate per-wrestler and per-venue inventories. Assign status to every imported component. | Every wrestler is selectable, has a portrait, moves, entrance and tested AI. Every arena supports the entrances, camera limits, ringside interactions and match types it advertises. |
| 6. Add four further catalogues | Prototype one performer, one distinctive move and one arena from each game before bulk import. Finish each pack only after its preview passes the same checks as Revenge. | Six sources coexist. Removing a donor leaves a named missing entry. Reinstalling it restores favourites, teams and saved cards without changing other data. |
| 7. Add rules and modes | Start with an existing match and an alternate win condition. Then move to more complex team structures, tournaments and season booking. | Verify win/loss, CPU strategy, referee decisions, time limits, draws, rematches and saves separately. Keep a stock rules preset. |

**4B. Switch styles mid-match** is an independent, lower-priority feature. Schedule it after the 4A pilot and its performance checks. It can run alongside roster work and never gates steps 5–7. Start by toggling from pause, then try a live binding at the bell, during a held grapple, under the ropes, on a camera cut and during a pin. Record the worst frame time and peak VRAM. Verify the same inputs, match time and collision results as 4A, even if a load fails.

The Test 4 stress case is DDP vs The Rock because the game uses a temporary copy of The Rock as the starting rig for DDP. The art pilot can proceed separately once the body and skeleton interfaces are stable.

## Catalogue and save design

- Keep stable keys for game, revision, content kind and original local ID. Store a separate identity link for alternate eras of a performer. A player can pick an era, its attire and its original entrance without losing either move set.
- Treat a wrestler, move, motion, music cue, effect rig and venue as different objects. Resolve a wrestler's references once when assembling the match. Preserve the original game's numeric range. Keep the host IDs wide through the UI, save file and move editor.
- Give each active participant a temporary match record. A stock skeleton can serve as a starting rig. Any remaining dependency on the starting wrestler's identity, attributes, AI or actions must be recorded and removed before claiming fidelity.
- Start with separate versioned files for imported content and creations. Write to a temporary file, validate, then publish atomically. Retain a backup when migrating versions. Keep original FlashRAM and CAWs independently readable.
- Validate user-supplied dumps locally and cache extracted data by source revision and importer version. Ship the importer, tests and original art. Keep donor images, decoded game assets and personal media local.

### Suggested donor order

| Source | First question to answer |
| --- | --- |
| WWF No Mercy | Which controls, action timestamps, collisions and save records form the baseline? |
| WCW/nWo Revenge | Can two completely separate identities share a ring with their own entrances and finishers? |
| WWF WrestleMania 2000 | Can two versions of one WWF performer coexist, including alternate attires, music and title presentation? |
| Virtual Pro Wrestling 2 | Which striking, submission and rule differences require game logic in addition to new data? |
| WCW vs. nWo World Tour | Can earlier models and motion tracks be converted without breaking hands, feet or opponent contact? |
| Virtual Pro Wrestling 64 | Which early-format work is reusable, and how should aliases, original Japanese strings and search behave? |

This order is a proposed development sequence. It makes no assumption of file-format compatibility between games.

## The GameCube look

Use a shared skeleton pose and animation clock. Render classic meshes or a new set of hand-built meshes driven by those same transforms. Aim for rounded shoulders, elbows and hands, stronger facial silhouettes, individual boots and knee pads, and cleaner seams where body parts meet. Give the vinyl apron, leather, skin, denim and turnbuckles distinct responses to light. Keep the broad proportions, readable silhouettes and exaggerated impacts that make AKI matches easy to follow.

4A carries the largest art workload, particularly across six rosters. Start with DDP’s collar, hair and shirt as the seam test. Compare a donor’s parent links, pivots and solve order before building a new skeleton. DDP matches the host across all 20 pivots. For the first incompatible donor, map the bind pose and joint axes, then check paired holds, hands, head contact and foot planting before importing more wrestlers.

Separate the visual asset handles from simulation IDs in 4A. Keep one animation clock, one set of hit volumes and one move state. This leaves 4B as a renderer and memory-management change. For 4B, preload both sets for the active card. Switch at a frame boundary, keep the camera, HUD and audio running, invalidate incompatible lighting and motion history, then retire the previous GPU resources after the last frame using them finishes. On a missing model use the classic mesh for that item. On a low-memory system keep the current view until the other set is ready. Let players choose the HUD, RT and graphics style independently.

## Presentation work worth doing early

1. **Contact and weight.** Add grounded foot shadows, brief mat compression on impacts and limited rope vibration at contact. Move the visuals only. Keep collision and reversal windows fixed.
2. **Entrance direction.** Give each venue explicit stage, screen, ramp, apron, corner and camera marks. Add alternative ring entries, partner timing, a short entrance mode, local music start offsets and per-clip volume. An option to stay in the arena for every video can follow.
3. **Lighting and crowd.** Use light cues tied to the same clock as the music and pyro. Add short crowd reactions to near falls, believable flash photography and layered arena sound. Offer reduced flashing and independent smoke intensity.
4. **Broadcast presentation.** Rebuild the nameplates, spirit bar frame and clock as scalable shapes with individually redrawn glyphs. Preserve the original alignment, colours, blinking, timer and fill values. Add adjustable safe areas and HUD scale, then optional instant replays from a short buffer of poses and camera targets. Hide signs and HUD elements from temporal lighting history. Test tag commands, overlays and rapid camera cuts first.
5. **Performance.** Measure 1440p at 60 and 120 on the same card with RT off and Steady. Track frame times, dropped frames, shader compilation and peak memory. A 120 FPS target allows about 8.33 ms per displayed frame. Prioritise stable pacing and efficient lighting before a vendor-specific upscaler, frame generation or ray reconstruction. Smooth 60 still uses intermediate poses and 120 still interpolates. A higher simulation rate needs separate timing and gameplay validation.
