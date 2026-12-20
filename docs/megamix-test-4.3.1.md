# AKI Megamix Test 4.3.1

This is a follow-up to [Test 4.3](megamix-test-4.3.md). It keeps the same saves, roster, arena list and entrance library. The [50-wrestler and 20-arena test](aki-megamix-roadmap.md#menu-capacity-checks) stays in 4.4.

Extract the whole archive into a fresh folder, run **NoMercyRecompiled** and choose **AKI Megamix**. Keep your existing profile and ROM imports. Use **Entrances** to check the assigned audio or video for DDP and at least one original wrestler. FFmpeg must be available to the launcher for external audio.

## Retest in this order

Start with **60 (Smooth)**, **Interpolation Off**, **RT Off** and entrances enabled.

1. **Championship.** Replay the scene where The Rock became DDP. A fixed role for The Rock should keep his model even with DDP as the player. Check DDP's own scenes, then the next match. For a quick comparison, start the Intercontinental path with DDP Type 2 and watch the first backstage interview. Repeat as The Rock. Check a save and reload on the same path.
2. **Royal Rumble on Nitro.** Use an eight-person Rumble with a chosen order. Keep The Rock in the opening four and place DDP fifth in a recognisable outfit. Leave The Rock in the ring and eliminate someone else. Check the name, model, outfit, theme and moves together. Watch the entire run from the set to ringside. The floor should stay level until the slide.
3. **Reuse the spot.** Eliminate DDP. Check the next wrestler's model, moves and imported theme. Include a later entrant with no assignment and listen for their game music. Listen for the return to match music and try quitting during an entrance. The next match should start cleanly.
4. **Royal Rumble on RAW.** Start with DDP and have The Rock enter after DDP goes out. Check The Rock's normal moves and theme. The regular RAW ramp should still work.
5. **Kane on Nitro.** Start cold with Kane first, then swap him and Tazz. Check the stage columns, red lighting, hand drop, single bang, all four corner flames, smoke and fade. Play SmackDown and return to Nitro without restarting. Repeat with Steady RT and your usual interpolation setting. If the original stage effect appears, record the match type, entrance order, Type and whether the previous entrance was skipped.

## Why the symptoms differed

- **Championship** can cast the player and a scripted wrestler in different positions from the last match. The renderer checks the loaded model against the current scene role and takes its outfit from that role. The story script keeps control of the cast, opponents and venue.
- **Royal Rumble** reuses four physical slots. The game builds the next entrant's command table while the previous model can still be visible. The move conversion now reads the incoming participant's place in the order. The model and outfit change when the game commits them. This also handles the first four entrants, whose commands are built before the run-in count is published.
- **Mid-match entrances** use their own floor and music routines. Nitro supplies level ground for the run to the ring. The game still handles the slide and the apron. The run-in music request now uses the [entrance library](../linux/megamix/media.md#royal-rumble) with audio only. The game decides when to return to the match track.
- **Kane's ring pyro** had the correct sound cue. The renderer expected eight pairs of canvas triangles before the skirt. Nitro draws four groups of four. Both arrangements now identify the same point to draw the flames behind the ropes and wrestlers. Stage timing in arenas without video walls is unchanged.

## Verification and limits

- Linux software Vulkan captures showed the missing Nitro ring flames before the fix and all four jets afterwards. Checks covered both entrance orders with RT off and Kane first with Balanced RT and Steady updates. The occasional original stage effect did not recur during these checks. Hardware frame pacing and the cold-start sequence still need a playtest.
- An automated Rumble used the game's elimination flag to exercise repeated entries into one slot. DDP, Undertaker and Kane ran on level ground on Nitro. Separate generated tones were detected in the audio sent to SDL for all three. The reverse RAW run retained the slope. This checks audio routing, leaving volume, crowd balance and timing with your own recordings to judge by ear.
- DDP loaded all 111 existing converted actions in the opening group and as a later entrant. A separate tag match loaded the four attires and all 111 actions for each player. This does not extend the [partial Revenge moveset](../linux/megamix/revenge.md).
- The Intercontinental opener was checked separately with DDP and The Rock. In a separate test, setting the previous match slot to DDP while the scene requested The Rock left The Rock on screen. Automated tests also cover opposite roles in the same scene, a model change in progress and invalid actor data. The exact reported Championship chapter and a full title playthrough remain unverified.
