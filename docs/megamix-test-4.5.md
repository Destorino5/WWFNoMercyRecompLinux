# AKI Megamix Test 4.5

Test 4.4 passed the player’s roster and arena capacity checks. One bug remained at the end of the 40-person Rumble. DDP won, but the game picked The Rock’s music from the profile used to initialise him. The replay now looks up the winning wrestler and attire through **Entrances**.

## Getting started

Extract the whole archive into a new folder and run **NoMercyRecompiled**. Keep your current settings, imports and saves. The reported 20 FPS limit cleared after a restart. Its cause is still unconfirmed. If it returns, record the F9 figures before restarting.

- Choose **AKI Megamix**. Press N64 **L** once from **SUPERSTARS 1** to find DDP in **WCW 1998 1**. He still has four Types. For Nitro, open Arena and switch from WWF to WCW with **C-left** or **C-right**.
- The three launcher shortcuts, numbered copies and one-strike rule are retired. **Entrances** still manages media. **Start Game** keeps the regular roster and save.
- Your local No Mercy USA Rev 1 and Revenge USA imports are reused. Local media needs FFmpeg. Run `./NoMercyRecompiled --config-dir` to find the active profile. Before resaving a test event, back up `saves/aki-megamix/`. The old numbered slots resolve to the single DDP or Nitro. The numbers no longer identify separate competitors or venues.

## Essential playtest

Start with **60 (Smooth)**, **Interpolation Off** and **RT Off**. Use 1440p for the clothing and lighting checks. One pass through each case is enough to start.

| Check | What to look for |
| --- | --- |
| 1. Mixed Royal Rumble | Give DDP and The Rock clearly different tracks. Have DDP win a short ordinary Rumble. His track should start once at the replay, keep playing and stop when you leave. Try a Rock win as a control. Check normal elimination rules and an entrant who replaces an earlier wrestler. |
| 2. Entrances and pointer | On the first visit, try Back, then reopen and try Escape and controller B. Cancel the file picker, leave during a large scan and reopen. Unsaved changes should prompt once. Choose Save & close to keep them or confirm discard. Check the pointer after a focus change and in the in-game settings. |
| 3. Props | Compare Al Snow’s Head to Triple H’s bottle. Pick up, swing, drop and throw a weapon. Check the grip and flight, especially the first frame after a release. Check the timing of hits against Original 30. |
| 4. RAW | Watch Tazz’s nameplate as the camera changes to the ramp. Look for a missing title or an unexpected full-screen video frame. Try again with a local clip and skip at the cut. The next entrant should start cleanly. |
| 5. Nitro | Use DDP **Type 2**. Watch the diamond across his chest and his back as he raises his arms. The rails should already be visible during the walk and pose. Follow the run and slide. Check a stage fight and return. |
| 6. Matchup lighting | Compare **RT Off** with **Steady** on DDP vs The Rock and a stock pairing. Wait for the VS card to settle. Its brightness should match in both runs. Check that RT returns in the arena. Repeat the two entrance cuts with **2X**. |

For a failure, include the arena, match type, entrant order, attire, media assignment and graphics settings. A few seconds on either side of the cut or replay help locate the first wrong frame.

## What changed

- The winner lookup at `800DBB40` runs after the game chooses the live winner. The media player starts once per victory, even though the game checks the choice on successive ticks. DDP with no playable local theme uses the game’s neutral result cue. Original wrestlers keep their own fallback. The ordinary Rumble and the retired test share this replay path.
- Smooth 60 uses the solved hand transform for held equipment. Released objects get a halfway position and rotation when the two samples belong to the same object and form a valid motion. The game keeps its own 30 Hz physics and hit tests.
- The solo camera cut refreshes three native screen layers after the new camera is solved. The renderer groups the entrance display lists on the first frame after the cut. Nitro uses the arena’s rail mesh in the close-up, with the same material and a translated origin.
- DDP’s Type 2 print now shares ten overlapping texture rows and one colour table across the chest join. The rear texture keeps its wrap. The VS screen uses the game’s original lighting and fades. The selected RT mode stays available for entrances and gameplay.

## Scope

The close-up and the arena still use different sets. Nitro’s floor, distant towers and framing can change at the camera cut. A full single-set entrance remains a separate experiment. Match collision, AI, room boundaries and backstage routes are unchanged. DDP’s moveset conversion remains partial. The paired Diamond Cutter is scheduled for Test 5.

The [roadmap](aki-megamix-roadmap.md) covers what follows. Technical notes cover [motion](../linux/megamix/walk.md), [Nitro](../linux/megamix/nitro.md), [DDP](../linux/megamix/revenge.md) and [media](../linux/megamix/media.md).

## Build checks

- Linux runtime suites passed 327 renderer, 195 game runtime and 92 interface tests. The six Python build checks, local media tests and standalone roster, venue, stage, walk, cue and DDP checks also passed. The standalone capacity tests still exercise 50 wrestlers and 20 arenas.
- In an accelerated 40-DDP replay check, the mixer started DDP's assigned audio once. Separate mixed Rumble runs used distinct synthetic tones for DDP and The Rock. The winning tone followed the correct wrestler in both directions. The test harness advanced the queue and eliminations. Those controls are absent from the build.
- Software Vulkan captures kept Tazz’s lower third across the RAW camera cut at Original 30, Smooth 60 and Smooth 60 with 2X, with RT off. Nitro showed the railings before DDP's sprint. The settled VS frames were pixel-identical between RT off and Steady for DDP vs The Rock and The Rock vs Undertaker.
- Scripted SDL events exercised repeat visits to Entrances, mouse Back, Escape, controller B, the discard prompt, focus changes and a failed picker request. A real desktop file picker, weapon handling in a live match, the shirt at 1440p, hardware RT walkouts and sustained frame pacing still need a player check.
