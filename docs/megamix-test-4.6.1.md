# AKI Megamix Test 4.6.1

This build revisits the entrances from [Test 4.6](megamix-test-4.6.md). Tazz and DDP keep their walkouts, cameras and pyro cues. Wrestlers imported from Revenge now have a fallback theme.

Extract the whole archive to a fresh directory and choose **AKI Megamix** in the launcher. Keep your saves, media assignments and existing No Mercy USA Rev 1 and Revenge USA imports. Use N64 **L** from SUPERSTARS 1 to reach WCW 1998 1. Use **C-left** or **C-right** in Arena to switch to WCW.

## A short playtest

Start with **60 (Smooth), Interpolation Off, RT Off**. Repeat the water and lighting checks with **Steady RT**. Try one skip with **2X** enabled.

| Match | What to watch |
| --- | --- |
| Triple H with Stephanie vs The Rock on RAW | The camera follows the last stride into the bow. Colours sweep across his shoulders. The first spray leaves his mouth and travels forwards. Watch both rails as the pair walk straight towards the ring, turn left and round the steps. |
| Same match on Nitro | Check the level aisle. Triple H climbs onto the left apron, turns, looks up and sprays a fine mist. Stephanie stays on the floor, turns to the crowd and performs one applause action. She should stay in shot. |
| The Rock in either match | He slides in, approaches the corner from inside the ropes, steps up and raises his arm. Look at each boot on its own middle rope during the hold and watch the descent. Check the facial expression still reads clearly. |
| Kane vs Tazz | Kane steps onto the apron, presses down the top rope, clears it with both legs and walks to the centre. Check the hand drop, four corner jets and fade from red. Check Tazz still comes out on the drop. |
| DDP vs The Rock | Compare an entrance with no local soundtrack to one with an assigned song. Check the next entrant keeps his own music. Try a different DDP outfit or venue and restart once. |
| Skip and rematch | Skip during the bow, climb, spray or rope pose. Check that the next entrance and the match have normal sound, lights, ropes, controls and camera. |

## How Revenge music works

Each profile gets a random seed. The game combines it with each imported wrestler’s roster ID to pick one of Revenge’s two entrance tracks. The choice survives a restart and applies across outfits. More than one wrestler can get the same track. DDP is the playable Revenge entry in this build.

A separate music assignment takes precedence, followed by the audio of an assigned video. A silent video can play alongside a Revenge theme. To hear the fallback, use an entry without local audio or note the current assignments before temporarily clearing the song and any video with sound. A new profile or ROM import is unnecessary.

Listen for the same theme when DDP wins a Rumble. The standard No Mercy roster keeps its own music. The fallback uses the two sequences and instrument samples from your installed Revenge cartridge through the game’s own player. It needs no download or external decoder.

## Verification and limits

Software Vulkan runs covered the RAW and Nitro approaches, the two spray directions, the manager action, the corner salute and Kane’s step-over. Audio checks covered both fallback choices, a local audio override and the winner selection in a scripted Rumble. The renderer, runtime, UI, media, build helper and Megamix checks passed.

Hardware ray tracing, high-resolution contact with the ropes and the appearance of the new colour sweeps still need a player check. The game continues to use separate stage and arena rooms. The aisle framing addresses the guardrail overlap in the reported angles. Venue-specific geometry work remains on the [roadmap](aki-megamix-roadmap.md#continuous-stage-aisle-and-ring).

See the [entrance motion](../linux/megamix/walk.md), [water and lighting](../linux/megamix/pyro.md#water-and-overhead-lights) and [music](../linux/megamix/media.md#revenge-theme-fallback) notes for implementation details.
