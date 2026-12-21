# Test 8 · Souled Out, Glacier and WCW 1998 2

Extract the full archive into a fresh directory. Keep the existing profile and open **AKI Megamix**. The two local USA cartridges are still required. Use the mapped **L** from **SUPERSTARS 1** to reach **WCW 1998 2** and again for **WCW 1998 1**. On Arena, switch brands and move down twice from Nitro.

| Left | Centre | Right |
| --- | --- | --- |
| Disco Inferno | Meng | British Bulldog |
| Jim Neidhart | Glacier | Kanyon / Mortis |
| Saturn | Van Hammer | Empty |

Each new slot has all four Types and its own entrance media assignment. On the shared Kanyon slot, Types 1 and 3 use **Kanyon** and Types 2 and 4 use **Mortis**. Each has a separate WCW 1998 entry in Entrances. The shared slot keeps the same moves and career identity.

## First playthrough

1. **Check the first click.** Enter Arena and switch WWF to WCW and back without moving vertically. Listen for one click per change. Confirm Souled Out, then check the preview, the match graphic, the canvas, the pads and the result screen. Switch back to RAW and look for leftover WCW art.
2. **Glacier vs Kanyon at Souled Out.** Start at 60 Smooth, interpolation Off. Give Glacier a recognisable video. Watch for moving images on the prop from the ring and from the stage camera. Try Z twice. Look for a clear turn around the side, a stage pop, six sweeping blue lights in two rows and white lasers through the pose.
3. **Follow the snow.** The camera should widen as Glacier approaches, tighten at entry and follow his climb to the second rope. Check for a cheer on the pose. Snow should last through the walk back to centre, the spinning and flashing circle, two strikes and the salute. Listen for two short reactions and a final cheer. Check that the next wrestler gets normal lighting. Skip during the climb and during the routine on separate runs.
4. **Repeat with Steady RT and then 2×.** Compare the light on the mat and on the wrestler, laser visibility, frame time and snow across cuts. The sequence has flashing lights. The stock-effects override disables the new effects.
5. **Change Kanyon to Mortis.** Assign visibly different files, save and restart. Try all four Types, including in reversed player order. Check the participant portraits, names, entrance audio, video, winner music and a late Rumble entry. Make sure choosing one leaves the other assignment intact.
6. **Booker T vs WCW Jericho at Havoc.** Look at the canvas from the normal hard camera. Watch the leading boot, grave props and barrier at the opening turn. Listen for a distinct stage reaction and a second one in the ring. WCW Jericho should get boos. Compare with Buh Buh Ray. Check Goldberg separately.
7. **Remaining imports.** Try every Type, both running grabs, held A+B, the corner and the specials. Try a tag, Random, a tournament, saved PPV, Rumble, a normal Championship selection and a rematch. Check that a different entrant, a skipped entrance and a restart leave stock opponents intact. Scripted Championship bookings retain their assigned venues and cast.

For a direct exhibition after installing the cartridges, run from the extracted directory.

```sh
./NoMercyRecompiled --megamix glacier,kanyon,souled-out
./NoMercyRecompiled --megamix disco-inferno,saturn,souled-out
./NoMercyRecompiled --megamix booker-t,jericho,havoc
```

## Import notes

- The game reads the models and four outfits from the local Revenge cartridge. The private package adds 16 supplied photo cutouts in `assets/megamix`. The menu encoder reduces each to the original 64×64 indexed format with 15 colours and transparency. DDP keeps his existing photo. The photo set lacked WCW Chris Jericho, so he keeps his previous portrait until a local `jericho.png` is supplied.
- Each new wrestler has 131 command assignments. Across this page, 750 of 1,048 compared lead key streams match exactly before private motion substitutions. Other commands use compatible No Mercy choices. A matching stream alone does not establish identical damage, contact timing or opponent reactions. Held A+B uses a heavy strike. Disco and Saturn have the same front and rear running pairs in Revenge. The other six source records leave those pairs blank.
- Souled Out uses the cartridge's distant set and detailed stage. Its three screen strips share one continuous video surface. Only the face of the screen takes video. With no local movie the game uses its normal reel or affiliation fallback. The wider route uses the screen's clearance. Havoc keeps its own bend.
- Glacier uses existing game motion tracks for the climb, return, martial arts sequence and finish. The camera, lighting and sound cues are timed on the game clock. The beams and circle are drawn in world space. Vulkan ray queries test occlusion toward the strongest contributing source at each lit surface. The same moving lights remain visible with RT off. The snow uses a continuous world-space particle clock across the cuts.
- The normal and extended entrance paths share the original two areas. Moving between them still involves a camera cut. Future work on Goldberg and removable gear is on the [roadmap](aki-megamix-roadmap.md#presentation-follow-ups).

| Wrestler | Front running grab | Rear running grab | Basis |
| --- | --- | --- | --- |
| Disco Inferno | Running neckbreaker | Face crusher | Revenge |
| Meng | Sambo suplex | Release German | Inferred |
| British Bulldog | Sambo suplex | Release German | Inferred |
| Jim Neidhart | Running DDT | Bulldog | Inferred |
| Glacier | Headscissors | Bulldog | Inferred |
| Kanyon / Mortis | Running DDT | Release German | Inferred |
| Saturn | Running neckbreaker | Face crusher | Revenge |
| Van Hammer | T-bone suplex | Release German | Inferred |

## Checks performed

Cartridge checks covered all 68 material sets, mixed four-player draws, command categories and the private motion paths. The menu, cue, walk, venue and media tests cover the second page, both identities and all 93 media keys. Software Vulkan captures covered the Havoc turn and print, the moving video in both views, Glacier's snow, climb and centre routine. An inline ray-query smoke test reached the stage. The packaged executable was also launched separately. Hardware RT performance, exact audio character, controller feel and complete playthroughs in every mode still need a player check.
