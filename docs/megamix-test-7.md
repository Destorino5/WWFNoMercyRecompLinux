# Test 7 · WCW 1998 and Halloween Havoc

Extract the whole Linux archive into a fresh folder. Keep your existing profile and media. Open **AKI Megamix** with your USA Rev 1 No Mercy and USA Revenge imports. Press the mapped N64 **L** once from **SUPERSTARS 1**. On the Arena screen, use the brand arrows to open **WCW** and scroll down from Nitro to **Halloween Havoc**.

| Left | Centre | Right |
| --- | --- | --- |
| Diamond Dallas Page | Roddy Piper | Goldberg |
| Bret Hart | Chris Benoit | Rick Steiner |
| Fit Finlay | Booker T | Chris Jericho |

## Start with these matches

1. **Goldberg vs Booker T at Halloween Havoc.** Start with 60 Smooth, interpolation off and RT off. Watch the opening from the side of the giant mask to the centre of the stage. Watch their feet during the turn. They should stay on the deck and clear the face before coming across. Look for low fog at both grave banks, including when you fight up on the detailed stage. Walk back to the ring.
2. **Goldberg.** Four jets close over him. Look for the bowed head, a clear breath from the mouth as the camera comes round, then the second burst behind his salute. Check that he walks to the ring. The sequence starts at the set. The optional backstage escort is a later task.
3. **Booker T.** His Revenge arm raise cues the four flame columns. Check the hands against ignition, the sound and the light on his skin. Swap the order and skip Goldberg during the sparks. Booker should start cleanly. Try both on RAW as well.
4. **WCW Jericho vs WWF Jericho, then WCW Benoit vs WWF Benoit.** Give each edition a different file in **Entrances**. Try matching by year and a manual change. Check select, VS, entrance, music, taunts, submission, winner, replay and rematch. Check WCW Jericho vs Tazz too. Both games use the same local number for those two. On RAW check the screen. At Havoc use **Z** to view a movie, then return to the live entrance.
5. **Four different wrestlers, all Type 1.** Try Hart, Booker, Finlay and Steiner on Nitro. Check skin, trunks, hair and move ownership after grapples and tags. Try selecting them in a different order. Then switch back to RAW and check for stale branding, smoke or music.

With both games imported you can also go straight to a singles match from the extracted directory.

```sh
./NoMercyRecompiled --megamix goldberg,booker-t,havoc
./NoMercyRecompiled --megamix jericho,chris-jericho,raw
./NoMercyRecompiled --megamix benoit,chris-benoit,havoc
```

## Four Types and a move to try for each wrestler

Cycle through all four on Superstar Select. Confirm a different Type for each player and check it in the match. Some authentic changes are palette swaps. The comparison below follows the cartridge's four outfit records in order.

| Wrestler | What changes across Types 1–4 | Try in the ring |
| --- | --- | --- |
| DDP | 1 and 3 share the base gear. 2 and 4 each have their own kit. | Running Cutter, standing Cutter and the chest seam during the diamond pose |
| Piper | First three share a kit with three colours. 4 changes kit. | Punch combination and rear sleeper |
| Goldberg | Four colour settings on one kit | Spear from a run, then the Jackhammer |
| Hart | Head changes at 3, kit changes at 4. Check the reversed colours on 2 and 3. | Both running grabs and the Sharpshooter |
| Benoit | Two kits in the order A, B, B, A. 3 and 4 change colour. | Multiple Germans, whip Crossface and ground Crossface |
| Steiner | 1 and 2 share the kit. 3 and 4 each change it. | Front powerbomb pin, then running shoulder block |
| Finlay | Four colour settings on one kit | Tilt-a-whirl piledriver and STF |
| Booker T | Alternating kits with different colours on the last pair | Axe kick, rear walking side slam and whip press |
| Jericho | Four colour combinations on one kit | Running wheel kick and the Liontamer submission |

The launcher keeps the two 1998 and 2000 editions separate. WCW media keys end in `roddy-piper`, `goldberg`, `bret-hart`, `benoit`, `rick-steiner`, `fit-finlay`, `booker-t` and `jericho`. DDP keeps `ddp`. With no local theme, each uses one of Revenge's two scores. DDP keeps the supplied photo. The eight newcomers use transparent head cutouts made from the imported model art. A local square PNG with the matching key under `assets/megamix/` takes priority after restart.

## Running and held inputs

Hart has both running pairs assigned in the source. The other seven front and rear choices below are inferred. The running strike and an Irish whip return are separate commands. Held A+B draws from the heavy strike choices. Where the two host command categories differ, the last column shows both choices in command order 190 and 205.

| Wrestler | Front running grab | Rear running grab | Held strike |
| --- | --- | --- | --- |
| Piper | Running DDT | Bulldog | Sidekick 02 |
| Goldberg | T-bone suplex | Release German | Spinning back kick |
| Hart | Running neckbreaker | Face crusher | Sidekick 02 |
| Benoit | Running DDT | Release German | Sidekick 02 |
| Steiner | Sambo suplex | Release German | Hard headbutt / Front kick 05 |
| Finlay | Running DDT | Half nelson suplex | Hard headbutt / Front kick 05 |
| Booker T | Neckbreaker | Face crusher | Spinning wheel kick / Chop 02 |
| Jericho | Headscissors | Bulldog | Sidekick 02 |

## Coverage and remaining comparisons

- The importer reads the full motion tables. For eight newcomers it binds 131 commands each. The two-cartridge check found 755 matching lead motion streams out of 1,048 assignments before private motion substitutions. That comparison excludes the four-byte header. Some moves share a stream. It does not establish matching opponent reactions, timing or damage. Hart's running pairs have separate checks. Several actions use the closest No Mercy rule or motion, including the host Jackhammer. Flag an incorrect move with wrestler, input, facing, position and special state. Unmapped situations, damage, CPU preferences, size and stance can still use host defaults. The [DDP audit](../linux/megamix/revenge.md) covers his separate conversion.
- Stage and ring poses come from Revenge. Piper, Hart and Benoit share the stage motion. The walk, sprint, ring entry and camera connect those poses using the existing entrance system. The approved DDP effects remain. Only Goldberg and Booker have new special effects on this page.
- Havoc has a distant set and a detailed playable set. Its aisle is flat. The mask and graves sit outside the fighting lane. The ring still uses the host collision layout. The canvas combines the logo and mat in a single texture, so the print loses detail. Check the preview, lower third, corners, ropes, steps and barriers and a trip up to the stage in both directions.
- Try singles, tag with a manager, multi-person, a Rumble with a late entrant, tournament, saved PPV and Championship wherever the usual selectors appear. Check Random, Back, a restart, chapter dialogue and the match result. Scripted opponents and venues keep their assignments.
- Repeat the two special entrances at 30 Original, 60 Smooth and 60 Smooth with 2×, then with Steady RT. Check brightness and sound across skips, especially with other entrants still to come. Note F9 before, during and after the sparks. Check with OBS closed first if the whole game runs at 20 FPS.

Software Vulkan checks included Goldberg and Booker at Havoc, both versions of Jericho and Benoit, Hart vs Piper, and Steiner vs Finlay. A four-player test fixture also reached the match with four different imports. The cartridge checks exercise all 36 material sets and the command categories. Hardware ray tracing, high refresh, human input timing, every mode and every move still need playtesting.
