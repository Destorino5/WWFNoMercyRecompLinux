# AKI Megamix roadmap

The aim is a single wrestling game with a six-game roster, interchangeable arenas and a graphics switch you can press during a match. Keep No Mercy's controls and timing as the reference. A player who changes graphics during a grapple should see the same hold, at the same point in the animation, with the same result.

The 30, 60 and 120 FPS options are on main. [Test 4](megamix-test-4.md) introduced singles Exhibition and a launcher media library. [Test 4.1](megamix-test-4.1.md) moves DDP into the regular roster grid on the experimental branch. Classic graphics remain the baseline.

Follow the [project directives](../CONTRIBUTING.md#aki-megamix-project-directives) throughout. [Test 4.2](megamix-test-4.2.md) retires the temporary Nitro picker. [Test 4.3](megamix-test-4.3.md) completes the three preview choices, adds the four Revenge attires and takes DDP and Nitro through the normal selectors before testing capacity.

## Playtest schedule

Include an Apple silicon Mac build alongside Linux for every test through **30 December 2026 inclusive**. Use the existing profiles. Check Entrances with a saved video, app switching and clean shutdown before moving to gameplay.

| Build | Scope | Acceptance checks |
| --- | --- | --- |
| Test 4 | Select DDP in **WCW 1998 1** and choose Nitro. Assign entrance video and music by edition. | Face The Rock on RAW and Nitro in both orders. Check names, moves, entrances, rematches, original saves, both Jericho mappings and frame rate after restart. |
| 4.1 | Give DDP a separate wrestler ID in the normal **WCW 1998 1** grid. Use the original portrait and preview presentation. | Face The Rock with every attire in both orders. Confirm, cancel, reselect, use Random and rematch without losing a stock or CAW slot. |
| 4.2 | Add Nitro to the original arena list, use the native matchup strip and load its 3D set for walkouts and stage fights. Carry the DDP preview and Kane lighting fixes here. | Check the diamond taunt at Smooth 60, red at ignition, fade after the post flames, arena preview, bonus rows, wrapping, names, stage throw, return and rematch. Compare against a stock match. |
| 4.3 | Check DDP's preview, four attires and white triple blast. Open the roster and Arena list across match types and let Kane and Tazz use their stage cues at every venue. | Check both preview orders, four players, story restrictions, bracket advancement and Pay Per View cards. Match the blast to the hand drop, check the smoke, then skip and replay. Record timing differences at venues without video walls for later. |
| [4.3.1](megamix-test-4.3.1.md) | Keep wrestlers independent through Rumble eliminations and Championship scene changes. Correct Nitro run-ins, music and Kane's post flames. | Run DDP and The Rock in both orders, then reuse the slot. Compare RAW and Nitro, check scripted roles and watch both Kane entrance orders on Nitro. |
| [4.3.2](megamix-test-4.3.2.md) | Hand DDP's entrance back to Championship dialogue safely and keep his attire on the results screen. | Replay Rebellion from a count-out and a save, with and without skipping. Verify both partners in the tag match. The Chapter 2 freeze passed player testing. Follow up on the Vulkan timing log in 4.4. |
| [4.4](megamix-test-4.4.md) | Separate WWF and WCW arena lists. Exercise 50 DDPs, 20 Nitros and an optional 40-DDP one-strike Rumble. Correct the Championship close-up, dialogue anchors and the Vulkan presentation stall. | Complete the [menu capacity checks](#menu-capacity-checks), check the winner and compare F9 in menus and matches. Replay Rebellion. |
| [4.5](megamix-test-4.5.md) | Retire the capacity test, resolve winner audio, correct the entrance cut, align Nitro’s rails and check launcher input, Smooth 60 equipment, DDP’s shirt and matchup lighting. | Compare DDP and Rock wins, first and repeat imports, held and released objects, RAW and Nitro cuts, the raised-arm pose and VS lighting. |
| [4.6](megamix-test-4.6.md) | Keep one timeline across venues. Add Z viewing, arena screens, original reels and faction badges, optional link imports, DDP’s pan, Kane’s fire cue, Tazz’s walkout, The Rock’s corner and Triple H with Stephanie. | Check the seven screens and two venues without one. Compare assigned and unassigned entrances. Verify the water shots, manager, lighting, right rail, chest seam and media cancellation. |
| [4.6.1](megamix-test-4.6.1.md) | Use the tall entry for Kane. Refine Triple H, Stephanie and The Rock on the existing sets. Give Revenge wrestlers a stable random music fallback. | Check the guardrails and boots on RAW and Nitro, both water shots and the manager action. Repeat an unassigned entrance, then try a custom song. |
| [Test 5](megamix-test-5.md) | Import the paired Revenge Diamond Cutter as an independent action with No Mercy combat rules. Add in-game button prompts for Steam Controller and Xbox. | Compare attack and fall, contact frame, impact, reversals, recovery and transition to a pin against the donor. Check controller diagrams and prompts after remapping, reconnecting and changing player slots. Exercise Steam Input's Gamepad layout and direct Xbox input. When Steam exposes an Xbox-style pad, provide a manual device-family choice. |
| [Test 6](megamix-test-6.md) | Replace the six creator stage patterns at their existing IDs. Add silent volumetric smoke for Tazz, temporary ORIGINAL test CAWs, more Revenge motion pairs, The Rock’s revised rope contact and mapped Arena controls. | Check every roster assignment and the three generic themes, creator persistence, skips, DDP in both positions, recovery and reversals. Compare RT off and Steady at 60/120. |
| [Test 6.1](megamix-test-6.1.md) | Add the red sky shot to Buh Buh Ray and D-Von. | Check the raised and flat landings, the first sound, skipping, the second entrant and an unchanged ORIGINAL3. Defer The Rock's brief foot clip during the climb to polish. |
| [Test 7](megamix-test-7.md) | Complete the first WCW grid and add Halloween Havoc. Give Goldberg and Booker T their signature entrances. | Check the two Jerichos, the two Benoits, all four Types, the stage route and move differences. |
| [Test 7.1](megamix-test-7.1.md) | Refine the WCW entrances, crowd reactions and Halloween Havoc artwork. | Compare the bend, Goldberg’s final bursts, Booker’s two-second hold and the ring print with and without RT. |
| [Test 8](megamix-test-8.md) | WCW 1998 2, Souled Out and Glacier. Share Kanyon’s slot with Mortis and keep independent media. | Check the central screen and route, the second-rope pose, snow and laser routine, both alternate assignments and the Havoc fixes. |
| [Test 8.1](megamix-test-8.1.md) | Keep each Type and name through VS, protect local media and share depth for opaque models. Refine Glacier and Booker and introduce Goldberg’s security walk. | Check both player orders, brand changes on row zero, skip handling, camera occlusion and the profile copy after a restart. |
| [Test 9](megamix-test-9.md) | WCW 1998 3 and Bash at the Beach. Rebuild Goldberg’s escort with the native corridor and CAW parts. | Check Glacier’s exit, both crowd cues for Booker, single nameplates, frame delivery, the six new profiles and both stage views. |
| [Test 10](megamix-test-10.md) | WCW 1998 4, Starrcade, La Parka’s chair and photos for pages 3 and 4. | Check the screen quadrants, Bash’s hut and floor, Goldberg’s corridor, Booker’s cheer, chair rules and running grabs. |
| [Test 11](megamix-test-11.md) | Last 32 main Revenge wrestlers, SuperBrawl VIII, shared nWo themes, Sting’s cable, La Parka’s grip, Booker’s crowd mix and Juventud’s masks. | Verify both opening weapons, group inheritance, mixed lineups, the stage cheer and the last five pages. |
| [Test 12](megamix-test-12.md) | Review all 63 move banks, resolve shared and individual motions, transfer verified combat parameters, revisit the last photo crops, SuperBrawl and La Parka. | Check both roles through impact and recovery, stock opponents, No-DQ opening weapons, entrances and saves. |
| [Test 12.5](megamix-test-12.5.md) | Split ten WWF alternates into two pages. Restore the Revenge Special taunts, La Parka’s stage motion and Sting’s bat. Test Konnan’s rear corner, Bulldog’s neck and six sets of WCW graphics. | Check former slot partners in the same match, old saves and media. Try Konnan vs DDP with Special. Verify the six stage backdrops and entrance plates, then return to RAW. |
| [Test 12.6](megamix-test-12.6.md) | Reorder the WWF stables, retain the WCW stage through confirmation, flatten the Havoc plate and close Bulldog’s collar. Check Mac Entrances, AltTab and exit. | Browse both ways, confirm a WCW card, check Bulldog from behind, reload video assignments and quit from a match. |
| Follow-up | Resolve remaining move differences and check AI, damage, submissions and reversals. | Recheck existing saves and mixed lineups before expanding to the next game. |

After the initial prompt tests, verify Nintendo and PlayStation layouts on real hardware, including swapped face-button positions, their own symbols, keyboard transitions and mixed local controllers. Each prompt should resolve the active player's actual binding.

**Test 5 feedback.** The playtest confirmed the chest repair and the distinct front Diamond Cutter. Keep the diamond pose in regression checks. Test 6 follows up on The Rock's position and extends controller prompts to the added Arena category label. Keep the remaining host-only controls, abilities, damage, AI and match-specific rules in the move audit before broad roster expansion.

## Revenge import plan

The owner will flag iconic entrances at the start of each page. Use the agreed footage or in-game cue for those. Keep the ordinary entrances faithful to the cartridge motions. Keep each batch playable through the regular menus. Finish its playtest and resolve any missing content or identity mix-ups before expanding again.

### First page and arena

Keep DDP in his existing **WCW 1998 1** slot. Bring over the seven others on his Revenge page. Use the ninth place for the WCW edition of Chris Jericho so we can test him against his WWF counterpart immediately. Moving Jericho forward from the cruiserweight group is the agreed exception to the source grouping. Keep a single WCW Jericho entry.

| Left | Centre | Right |
| --- | --- | --- |
| Diamond Dallas Page | Roddy Piper | Goldberg |
| Bret Hart | Chris Benoit | Rick Steiner |
| Fit Finlay | Booker T | Chris Jericho |

Start with **Halloween Havoc**. Its distinctive set makes it easy to spot any Nitro geometry or signage left behind after switching venues. Use the version on the Revenge cartridge. Test DDP vs Goldberg there and on Nitro, then play both editions of Jericho on RAW and Havoc. Test WCW Jericho against Tazz too. Both carry local ID `0x0303` in their own games. Match identity must include the source game.

### Batch order

The supplied USA cartridge's group table at `0x3B0F8` has nine main groups with 63 records in total. This includes entries that need checking for completeness. The outfit table at `0x37310` has four distinct records for every name in the first grid. Some differences are colours. Wrath's row points to the same default choice four times. Test 9 includes Wrath with all four Types identical. Record any other unfinished data for review.

| Round | Selection page | Arena work |
| --- | --- | --- |
| 1 | WCW 1998 1 with DDP and eight additions | Halloween Havoc |
| 2 | WCW 1998 2, Disco Inferno through Van Hammer | Souled Out |
| 3 | WCW 1998 3, Nagata through Stevie Ray | Bash at the Beach |
| 4 | WCW 1998 4, Eddy Guerrero through Alex Wright | Starrcade |
| 5–9 together | nWo Hollywood, nWo Wolfpac, Raven’s Flock, EWF and DAR | SuperBrawl VIII completes the six venues. Recheck collisions, cameras and lighting on each. |

Preserve the smaller groups and their empty cells. Keep branded stables separate. Leave managers and other incomplete entries for explicit decisions. Test 12.5 puts the ten named No Mercy alternates on two independent WWF pages. Keep The Godfather and The Goodfather together with their distinct presentation.

### What counts as a finished page

1. **Identity and saves.** Give each edition permanent wrestler, motion and media keys. Preserve DDP, Nitro, old numbered test saves and the existing WCW Jericho media key. The 4.4 stress records resolve to DDP and Nitro today. Reserve those numbers or migrate by save version before issuing new IDs. Load a real four-person match with different models and moves. The capacity test shared assets.
2. **Model and all four Types.** Read the donor's face, gear, colours, accessories, proportions, stance and skeleton. Verify all four at select, on the VS screen, during a taunt and in a hold. Keep authentic palette changes. Investigate gaps and duplicate records individually. Stop for a decision if the source cannot supply a finished result.
3. **Portrait.** Start with a period WCW headshot. Match DDP's eye line, head size, cutout, background, contrast and final downsampling. Compare the whole page beside a stock grid. Ask for a reference if the era, likeness or mask is uncertain. Use supplied or approved art for fictional wrestlers.
4. **Full moveset.** Audit each context for both performers, including normals, specials, ground, corners, Irish whip, counters, ropes, tags, taunts and submissions. Reuse a native action after checking the reaction and event timing too. Import distinct motion pairs, transitions, sound and release markers. Keep No Mercy's match rules. Check weight, abilities, CPU choices and damage separately. Revisit DDP's nine populated default commands in the [move audit](../linux/megamix/revenge.md#what-the-move-count-means) before treating him as the template.
5. **Running and held inputs.** Read each front and rear running pair independently, including fields 171–174. An opponent running back from the ropes has a separate move. Use an assigned pair when valid. Fill an empty direction with a period-appropriate choice that fits the wrestler's style. For held A+B, use a heavy strike already in that wrestler's set. List each inferred choice by input so it can be reviewed or swapped.
6. **Entrance and media.** Give everyone a named **WCW 1998** entry in Entrances. Verify matching by year, manual music and video overrides, persistence, victory, run-ins, and fallback to one of the two Revenge tracks plus the correct WCW or nWo badge. Keep Z viewing, screen placement and screenless arenas. Use the donor's entrance motion and taunts. Build the approach, walk, ring entry, pose and handoff around those cues. Default to walking down the aisle and a cheer on the in-ring taunt. Document deliberate exceptions such as DDP’s sprint and WCW Jericho’s boos. Ignore randomly assigned Revenge smoke and pyro. Keep separately approved effects such as DDP's three white charges.
7. **Entrance review.** Play a full first pass in game. Record shared or ambiguous actions. Piper, Hart and Benoit share the stage motion `1D13`. Finlay uses `1D30`. Ask for feedback on the entrance beats that feel wrong. Use a targeted 1998 Nitro clip for a missing signature, uncertain staging, prop, manager, effect or timing. Confirm which version to follow before changing the choreography.
8. **Mode parity.** Repeat the same tests as DDP wherever the game offers a normal selector. Cover singles, tags, multi-person matches, Royal Rumble, PPV, tournaments and Championship. Include Random, back, reselection, both player orders, CPU, skip, replay, results, winner music, rematch and reload. Preserve scripted opponents and venues. Recheck Chapter 2 dialogue, run-in nameplates and stock and CAW saves.

### What counts as a finished arena

Use the normal **Arena → WCW** list with the mapped prompts, scrolling, wrapping, preview and native matchup graphics. Verify the ring, apron, posts, floor, crowd, rails, steps, lighting, distant set, close-up walkout and playable 3D stage. Check going up to the stage and returning. Match the actual floor height, blast sockets and screen locations. Try a singles match, tag, Rumble, saved PPV and a return to Nitro and RAW. Preserve every selector Nitro supports and every scripted restriction.

### Presentation follow-ups

- Revisit Sting’s Starrcade entrance for outfits 2 and 4. Keep outfits 1 and 3 and the existing No DQ bat handoff intact. Confirm the event reference before changing the choreography.

- Explore removable entrance gear with Glacier’s helmet and upper-body armour. Bind each piece to the correct joints, test detachment during an animation and clear it on a skip, camera change, rematch or transition to gameplay. Keep the four match attires intact.
- Revisit Goldberg’s spark curtain, final arm bursts, smoke and RT illumination. Compare with DDP and the upgraded No Mercy effects for density, timing and contrast. Keep this for polish.

- Test 9 uses the real hallway and Boss Man (old) uniform parts, then cuts to Goldberg’s stage walk. Keep an uninterrupted corridor-to-stage route for the unified venue work. Recheck skip, manager and opponent slots.
- Extend depth testing one pass at a time. Measure the cost of giving foreground crowd cards and translucent barriers true spatial depth. Preserve the appearance of the HUD, smoke, lights and signs.
- Keep The Rock's rope contact issue on the polish list. Complete WCW Jericho’s photo when the missing headshot is available.

### What comes with each test

Supply a roster grid, four-Type comparison, list of inferred moves and entrance choices, one short test per character, one arena checklist and a list of known differences. Run selection and command checks across the page before handing it over. Compare 30 Original, 60 Smooth and 60 with 2× interpolation, first with RT off and then Steady. Keep cosmetic follow-ups separate from broken identities, missing moves, bad saves or a mode that cannot finish.

## Follow-up to Test 4, before Test 5

Test 4 used The Rock's Type 1 selection to initialise DDP. That consumed an attire and required a second layer of menu graphics. In 4.1 the game carries DDP's own ID and draws both participants through its normal routines. His underlying skeleton and unconverted command defaults are a separate issue. Nitro has its own selection and presentation. It shares RAW's layout, collision and backstage connections. Prove the following with one wrestler and one arena before expanding either list.

| Area | What a player should be able to do |
| --- | --- |
| Superstar Select | Cycle to **WCW 1998 1** with the usual stable controls. See DDP in the grid, the green selection frame, his portrait, model and details. Match the supplied headshot to the stock crop, background, scale and contrast. Pick DDP and any of The Rock's four attires in either order. Exercise Random, Back and reselection. |
| Arena and VS | Scroll through Nitro in the normal list in both directions, including wraparound. See its preview, then its logo and both correct names in the original match graphic. Preserve the original type, green VS, translucent strip, timing and sounds. Return to RAW without any Nitro branding. |
| Match identity | Carry each choice through the entrance, moves, AI, HUD, results and rematch. Test both orders on RAW and Nitro, then a stock match and a restart. Verify that saves, unlocks and CAW capacity survive. Record any remaining borrowed behaviour separately. |

### Menu capacity checks

For 4.4 only, populate the same catalogue used by 4.3 with numbered test records. Use 50 DDP entries and 20 Nitro venues in total. Give every entry its own stable identifier, display name and selection state. Share the underlying art and motion assets. This checks menu and identity limits. It cannot measure the memory cost of 50 different models and 20 different sets.

- Fill **WCW 1998 1** through **WCW 1998 5** with nine entries each. **WCW 1998 6** holds 46–50. Try every grid edge, the four empty cells, both directions of stable rotation and the transition to and from the stock roster. Confirm 01 vs 50 and 09 vs 10 in both orders.
- Keep WWF as the default arena list. Switch with C-left and C-right. Scroll through Nitro 01–20 and every stock arena in both directions. Check numbering, thumbnails, wrap, cancel, selection, matchup, rematch and a reset. Verify that no two records alias each other and the game never indexes past an original table.
- Follow DDP 01–40 in the separate CPU Rumble, then check 41–50 through ordinary selection. Keep the strike rule isolated and remove the shortcut when retiring the temporary roster.
- Record the first failing ID, any truncation, frame times and memory use. Check originals, CAW capacity, media mappings and saves after the test. Retire the test catalogue after 4.4 and keep repeatable boundary tests for the real imports.

**4.4 result.** Player testing passed the numbered selectors and the 40-person Rumble apart from the winner’s music. The 20 FPS limit cleared after restarting. Keep its cause open if it returns. Test 4.5 restores one DDP and one Nitro. Run the standalone roster, venue and Nitro tests with `-DNM_MEGAMIX_CAPACITY_TEST` to repeat the 50/20 boundaries. The playable build has no stress-match rules.

**4.5 result.** The remaining reports concern the chest seam on all four outfits, intermittent Kane lighting and the right rail on Nitro. OBS closing coincided with recovery from 20 to 60 FPS in a running game. Retest before attributing it to a game setting or changing the presentation clock.

### Continuous stage, aisle and ring

Test 5 keeps the native room transition. RAW and SmackDown have ramps. Every other event uses a flat walk-in. The new Triple H and Stephanie route clears the steps in the measured layout. The Rock’s rope contact, both apron turns and DDP’s shirt still need a visual check at full resolution.

**Deferred barrier work.** The right rail can still pop around the cut in 4.6.1. Use the first continuous RAW prototype to compare the two guardrail meshes, transforms, visibility flags, camera clipping and depth with RT off and Steady. Repeat on Nitro. Confirm a single pair of visible rails stays aligned with collision through a full walk and a skip. Keep route intersections on the current entrance bug list.

Calibrate each venue’s walkout and pyro positions when the stage and arena share coordinates. Keep the same musical cues with or without a screen.

The [4.5 investigation](megamix-test-4.5.md) found two separate problems. The native title layers could still be positioned against the previous camera when RAW switched views. Nitro lacked its aisle rails in the close-up scene. Both can be addressed with the existing room layout. The cameras still cut, and the floor illumination and distant set can change. Keep the high-detail stage during the pose.

1. **Entrance continuity.** Compare the last stage frame with the first two arena frames under Steady RT and with local video. For a fully continuous shot, first measure whether RAW can keep the detailed stage, arena, Titantron and pyro resident together. Check draw order, lighting, memory, skips, repeats and frame times at 60 and 120 FPS. Use one set of marks and one actor timeline. Compare with Nitro’s flat aisle and its 2,300-unit offset.
2. **Playable floor.** Treat fighting on the ramp as a separate engineering task. Test slope collision, rails, camera bounds, CPU navigation and recovery, weapons, grapples, count-outs and a deliberate backstage transition. Keep normal backstage access until this works. Agree the cost and scope before changing match rules or retiring the existing transition.

### Regression checks and entrance refinements

- **Launcher.** Keep the pointer visible over the launcher and settings through gamepad input, loss of focus and file-picker return. Test Back, Escape and controller cancel on first open, after a picker, during a scan and with unsaved edits. Leave a reliable way out and protect saved mappings.
- **Optional link import.** Verify the per-edition link importer with real downloads on Linux and through Steam. Check for yt-dlp and FFmpeg, preview the assignment, support audio only or video with sound, and allow cancellation without losing an existing file. Keep local imports usable offline.
- **Smooth 60.** Compare Al Snow's Head and Triple H's bottle frame by frame. Check hands and weapons during pickup, swings, release, flight and landing. Keep game timing and hit detection unchanged. Compare Original 30, Smooth 60 and Smooth 60 with 2X.
- **DDP.** Hold the raised-arm pose at the same instant and inspect the shirt join in flat colour, textured and lit views. Compare 30 and 60 at the original resolution and 1440p with RT off and on. Separate a mesh gap from a texture or lighting discontinuity.
- **Lighting.** Compare The Rock vs Al Snow and DDP vs The Rock on the VS screen with RT off and Steady. Preserve intentional fades. On RAW keep Kane's arena dark from the first note until the stage blast, then hold red through the walk and ring pyro. Begin fading smoothly back to normal arena lighting as soon as the in-ring flames die away. Verify the transition at 30, 60 and 120 FPS, including a skip during the fade. Carry Tazz's walkout pulses into his intro. Check cuts, skips and the next entrant for leaking light cues.
- **The Rock.** Check the supplied game's climb, taunt and descent motions for a second-rope pose. Prefer an approach from the apron. Try the inside corner if it gives better foot and hand contact. Check the raised arm, head tilt, rope height, dismount and exit on skip before committing to either route.

## Longer-term engineering plan

These work areas can span several test builds. The numbers below refer to work areas.

| Step | What to build | What proves it works |
| --- | --- | --- |
| 1. Finish the first two matches | Compare DDP against Revenge, reconcile move variants, tune the entrance cameras, lighting and arena. Record repeatable matches with and without RT. | DDP and his opponent can trade places. No stock name, signature, video or ring branding bleeds through. Stock saves and creator slots stay identical. |
| 2. Expand the original selection screens | Feed the catalogue into the game's stable grid and scrollable arena list. Preserve the original controls, portraits, model previews, attire selection and match graphics. Extend to teams and saved favourites. | DDP vs The Rock in RAW and the reverse in Nitro. Then a four-player match with both and two CAWs. Reorder the catalogue, restart and replay both matches. |
| 3. Make move imports independent | Give each source action its own record, including both actors' tracks, timing, damage, spirit, reversals, counters, rope breaks, pin transitions and sound cues. Translate one complete DDP finisher first. | Play a front and a turnbuckle Diamond Cutter against a range of body sizes. Compare contact, landing, counter window and recovery against the donor. Test the CPU, a save/reload and a CAW using the move. |
| 4A. Select a graphics style before loading | Author an original GameCube-style DDP, a second wrestler, ropes, mat and a small arena kit. Choose Classic or GameCube in the launcher. Load one set per match and fall back per missing asset. | Compare the same recorded match in both styles. Verify silhouettes, contact, poses, shadows, entrances, frame times and memory at 1440p. Match time, input and results must be identical. |
| 5A. Finish one donor | Expand from DDP and Nitro to the complete Revenge roster and venues. Automate per-wrestler and per-venue inventories. Assign status to every imported component. | Every wrestler is selectable, has a portrait, moves, entrance and tested AI. Every arena supports the entrances, camera limits, ringside interactions and match types it advertises. |
| 5B. Give named alternates their own slots | Test 12.5 separates 10 of the 11 named No Mercy alternates. Preserve the existing media keys and map legacy wrestler and attire pairs to the correct person. | Select Taka vs Funaki and Jim Ross vs Jerry Lawler. Run the equivalent checks for every shared slot, including the four-person groups. Verify portraits, attires, entrances, names, rematches, old saves and intact CAW capacity. |
| 6. Add four further catalogues | Prototype one performer, one distinctive move and one arena from each game before bulk import. Finish each pack only after its preview passes the same checks as Revenge. | Six sources coexist. Removing a donor leaves a named missing entry. Reinstalling it restores favourites, teams and saved cards without changing other data. |
| 7. Add rules and modes | Start with an existing match and an alternate win condition. Then move to more complex team structures, tournaments and season booking. | Verify win/loss, CPU strategy, referee decisions, time limits, draws, rematches and saves separately. Keep a stock rules preset. |

**4B. Switch styles mid-match** is an independent, lower-priority feature. Schedule it after the 4A pilot and its performance checks. It can run alongside roster work and never gates steps 5–7. Start by toggling from pause, then try a live binding at the bell, during a held grapple, under the ropes, on a camera cut and during a pin. Record the worst frame time and peak VRAM. Verify the same inputs, match time and collision results as 4A, even if a load fails.

### Named alternates at the Revenge milestone

Test 12.6 keeps the split slots and changes their menu placement. Next, build distinct move banks for Funaki and Taka Michinoku and for Jim Ross and Jerry Lawler. Audit normal actions, taunts and specials for each person, then test both members of each pair together, including CPU control, rematches and old cards.

The [current catalogue](../linux/megamix/catalogue.h) distinguishes these people for media assignment. Test 12.5 copies each person’s existing outfits from the six shared slots. **The Godfather and The Goodfather stay in one roster slot.** Keep their separate gimmick-specific entrance sequences, theme and video assignments, selected by attire. Verify that switching attires and rematching restores the correct entrance without changing the other gimmick.

| Original slot | Additional independent entries |
| --- | --- |
| Taka Michinoku | Funaki |
| Terri | Debra |
| Ivory | Jacqueline |
| Mae Young | Fabulous Moolah |
| Earl Hebner | Howard Finkel, Paul Bearer, Michael Cole |
| Jim Ross | Jerry Lawler, Pat Patterson, Gerald Brisco |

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
2. **Entrance direction.** Give each venue explicit stage, screen, ramp, apron, corner and camera marks. Add alternative ring entries, partner timing, a short entrance mode, local music start offsets and per-clip volume. Keep the stage camera as the default and preserve Z viewing across the future continuous set.
3. **Lighting and crowd.** Use light cues tied to the same clock as the music and pyro. Add short crowd reactions to near falls, believable flash photography and layered arena sound. Offer reduced flashing and independent smoke intensity.
4. **Broadcast presentation.** Rebuild the nameplates, spirit bar frame and clock as scalable shapes with individually redrawn glyphs. Preserve the original alignment, colours, blinking, timer and fill values. Add adjustable safe areas and HUD scale, then optional instant replays from a short buffer of poses and camera targets. Hide signs and HUD elements from temporal lighting history. Test tag commands, overlays and rapid camera cuts first.
5. **Performance.** Measure 1440p at 60 and 120 on the same card with RT off and Steady. Track frame times, dropped frames, shader compilation and peak memory. A 120 FPS target allows about 8.33 ms per displayed frame. Prioritise stable pacing and efficient lighting before a vendor-specific upscaler, frame generation or ray reconstruction. Smooth 60 still uses intermediate poses and 120 still interpolates. A higher simulation rate needs separate timing and gameplay validation.

## Future arena lighting

Once entrance lighting is stable, give the **RAW and Nitro metal trusses** rough metal reflections with RT enabled. Aim for a brief, coloured reflection of the pyro that follows the viewing angle. Check which struts have geometry and which are painted into the set. Keep signs, video screens and gaps between struts clear. Test wide and close shots for shimmer, lingering highlights after cuts and frame time at 1440p in 60 and 120 FPS modes. Preserve the original appearance with RT off.

### WCW championship belts · backlog

Import the title belts from the player’s local Revenge cartridge. Catalogue the original belt models, artwork and eligible match types first. Give WCW titles independent identities, holders and save records. Use the existing championship selection, introductions, awards and defences. Test tag champions, vacancies, transfers and old saves without changing WWF champions or scripted story titles.
