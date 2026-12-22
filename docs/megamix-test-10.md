# Test 10 · WCW 1998 4 and Starrcade

Extract into a fresh directory, run **NoMercyRecompiled** and select **AKI Megamix**. Keep your current profile, cartridge selections and [entrance assignments](megamix-test-8.1.md). Begin with **60 Smooth** and **Interpolation Off**. Compare the same entrances with RT off and **Steady RT**.

## First five checks

1. **La Parka** — Pick him from WCW 1998 3. With disqualifications on, he should carry a steel chair on the way out and start empty-handed. Turn DQ off and he should have the chair at the bell. Try a swing, a drop, an opponent pickup and a rematch. Swap sides and skip the entrance. A different wrestler should never inherit the chair.
2. **Starrcade** — Change the arena brand to WCW using the mapped C-left or C-right control. Choose the fifth event. Assign a video with a recognisable face or lettering near the centre. The upper two screens share the upper half, and the lower two share the lower half. Watch it from the ring and the stage. Use Z on stage to compare with the full picture. The artwork between the screens and on the mat should stay put. Fight up to the stage and return.
3. **Goldberg and Booker T at Bash at the Beach** — Watch the open doorway, the guards’ shirt straps, Goldberg’s arms and the cut from the boardwalk to the aisle. The left hut should show the same video on both sides of the cut. Try one entrance with no movie assigned. Listen for a sustained crowd response as Booker holds his arms up, just after the flames start, then another at his ring pose.
4. **Superstar Select** — From SUPERSTARS 1 press N64 L once for WCW 1998 4. Cycle all four Types, including the masks. Check portraits on pages 3 and 4 and the updated WCW Jericho photo on page 1. Confirm the name and outfit on VS, during the entrance and in the match. Try a four-way with Psychosis, Rey, Juventud and Alex. Check that the last cell on page 4 stays empty.
5. **Moves and media** — Test the new running grabs from the front and the rear, misses, reversals, knockdowns and getting up. Try a corner move, a special and held A+B. Put the WWF and WCW versions of Malenko in the same match with different clips. Recheck those clips after a restart. Check the same distinction for Eddie and Eddy Guerrero.

## What came across

| WCW 1998 4 | Front and rear running grabs |
| --- | --- |
| Eddy Guerrero, Psychosis, Rey Mysterio Jr., Dean Malenko, Juventud Guerrera and Ultimo Dragon | Both wrestlers’ motion tracks come from the selected pairs on the Revenge cartridge. No Mercy handles the approach, misses and recovery. Check the end of holds that originally led into a pin. These currently end in a knockdown. |
| Chavo Guerrero Jr. | The source slots were empty. I chose headscissors and a bulldog. |
| Alex Wright | The source slots were empty. I chose a running DDT and a release German suplex. |

Each entry has four Types, an entrance, its own launcher assignment and 131 command bindings. The initial motion comparison found identical lead pose streams for 756 of the 1,048 bindings, before the additional running pairs. The rest use compatible or inferred actions. Held A+B uses a heavy strike. The comparison does not measure damage, contact or timing. WCW Chris Jericho keeps his existing slot and music assignment.

For automatic matching, put unlabelled clips in folders named **WCW 1998** or **WWF 2000**. An explicit era in the filename takes precedence. The importer leaves an ambiguous Dean Malenko clip for manual review. The WCW lookup uses `dean-malenko-98` so the existing WWF lookup can keep `dean-malenko`.

## Implementation and verification

- The entrance prop comes from the normal prop loader. At match setup, the live DQ flag, actor identity, seat and held-item state gate a separate call to the game's weapon allocator. The chair uses the normal pickup, collision and drop code. The hook runs at match opening. It does not equip later Rumble entrants or run-ins.
- Each Starrcade view uses a single decoded frame with four UV regions. Bash has a dedicated material for the hut and separate floor sections to prevent overlapping surfaces at the cut. Both use the normal local video or fallback image.
- The corridor now draws before Goldberg’s first visible body part. The guards’ moving vertices retain eighth-unit precision and their walk samples blend between steps. The corridor excludes the arena lighting pass. The next stage shot uses normal arena lighting.
- Booker’s stage roar starts seven game ticks after ignition. The flame voice alone uses a gain setting of 80 out of 128. On a diagnostic run, the native roar stayed active for 102 game ticks. Check how clearly it comes through with your music and volume settings.
- Automated checks covered the cartridge data, paired motions, normal and capacity selectors, both room lists, all four screen regions, entrance timing, chair rules and media assignments. Software Vulkan runs covered the four-colour screen test, the hallway and stage changes, and La Parka carrying and losing his chair. Hardware RT, player-controlled matches and the final sound balance still need a play pass.

The private test package includes the prepared portrait textures. Keep both cartridge images local. The source branch contains no cartridge data or personal photos from this batch.
