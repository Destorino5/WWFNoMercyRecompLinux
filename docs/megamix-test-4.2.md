# AKI Megamix Test 4.2

The main test is a Single Match at **WCW NITRO**. Choose the venue in Arena, pick DDP from the grid, watch him walk through the WCW set, then take the fight back up to that stage.

## Start a match

1. Extract the archive to a fresh folder. Keep the existing profile and entrance assignments. The game uses your own No Mercy USA Rev 1 and WCW/nWo Revenge USA images.
2. Open **Megamix Exhibition** in the launcher, then **Multi Play → Exhibition → Single Match → 1P vs CPU**. The command line equivalent for opening Exhibition is `./NoMercyRecompiled --megamix exhibition`.
3. On **Arena**, tap Up from **RAW is WAR** to wrap to **WCW NITRO**. Confirm with A. Enable entrances and choose rules that allow leaving ringside.
4. On **Superstar Select**, press the mapped N64 L from **SUPERSTARS 1** to reach **WCW 1998 1**. Hover over DDP for at least ten seconds to see the full animation before pressing A.
5. Start with **60 (Smooth)**, **Interpolation Off** and **RT Off**. Repeat the short checks with **Steady RT**, then **2X**. Keep the same display settings between runs.

## Sign off the 4.1 preview

- Watch DDP turn, lean back, raise his hands into the diamond and settle. The preview should stay clear of the confirmed portrait. Compare the cadence to The Rock on the adjacent page.
- Pick The Rock first and check DDP in the second slot. Cancel, change pages and reselect. Check the downscaled headshot and both confirmed portraits. The Rock should retain all four attires.
- If only DDP stutters, note which side and whether it happens during the idle loop, turn or raised hands. A short recording with the frame counter helps distinguish the model animation from general frame pacing.

## Check the venue and the lighting

| Test | What to watch |
| --- | --- |
| Arena | Scroll both ways and hold Down. Check preview and label. If both bonus arenas are unlocked, move through Backlash, Armageddon, Nitro and RAW. Use the L tab from Rules to return to Arena, then change to RAW. |
| Matchup | Try DDP vs The Rock in both orders. Look for the event logo on the original truss, native names, green VS and Single Match text. Check that RAW still gets its own logo. |
| Nitro walkout | Watch the opening, nested trusses, lit uprights, metal signs, raised WCW letters and flat walkout. Check a second entrant and an entrance skip. Music should work. Nitro has no movie screen. |
| Stage fight | Throw the opponent up the aisle into the stage room. Try a grapple, knockdown, reversal and a whip on each side near the WCW bases. Look for floating feet, hidden wrestlers, invisible walls or a trapped CPU. Return to ringside and repeat in the other direction. |
| End of match | Finish, rematch and return to selection. Start a stock match on RAW. Check that both identities, logos and lighting reset. |
| Kane on RAW | The opening shot stays dark up to ignition. Red begins on the first stage fire and carries through his walk and the four post flames. When those die, the arena should fade smoothly to normal in about 0.8 seconds. Check the next entrant with and without skipping. Try your assigned movie as well as the built-in playback. |

## Implementation notes

- **Superstar Select.** The preview resolves DDP's taunt request to Revenge motion `1D36`. The preview reduces the sideways root movement by three quarters so the turn fits the original column. The entrance clip and portrait are unchanged. The renderer now retains a joint's local transform for all the groups that reuse its matrix. Smooth 60 supplies intermediate poses on the same timing as the other previews. Game logic and source keyframes keep their original cadence.
- **Arena.** After No Mercy filters locked venues, the additional item gets tag `650B`. The ten original visible rows scroll over the available entries. The preview object stays at `650A`. Existing lettering and Nitro materials form the label and six native preview tiles. Confirmation carries persistent venue ID `564E0001` through the card. The original fixed-size layout tables still receive the compatible RAW layout. RAW remains independently selectable.
- **Stage.** The importer reads the close-up geometry and textures from Revenge archives `03E` and `03F`. Four truss frames, signs, letter faces, sides and bases share the same camera and depth buffer as the wrestlers. The bases are rotated to follow the stock collision walls. The playable stage retains No Mercy's sloping exit. The entrance uses a flat aisle.
- **Kane.** The original stage command starts the red lighting on the same tick as the jets. The house colours recover over 24 game ticks after the post effect finishes. Skipping clears the cue. The movie and HUD keep their own colours.

## What has been checked

Isolated Linux profiles and software Vulkan were used with RT off. Checks covered the Arena list, both player orders, the native VS graphic, the preview motion, Kane's lights, the 3D walkout, stage combat and a return to ringside. The stage test supplied the native transition request and participant order through the test harness. The physical throw, human controller input, rematches, hardware RT and 120 Hz pacing still need a playthrough. The harness is separate from the executable.

Standalone checks cover all four bonus-venue combinations, private file and triangle bounds, roster identities, animation loading, lighting cues, local media and the runtime. The software renderer provides frame-by-frame comparisons. Its speed does not predict performance on a gaming GPU.

The in-ring camera still sees Revenge's lower-detail set. The cut between the stage and the arena remains a separate investigation for 4.4. The next [roadmap](aki-megamix-roadmap.md) step is the 4.3 menu stress test with 50 distinct DDP records and 20 Nitro entries. This build contains one of each.
