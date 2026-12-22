# AKI Megamix Test 12.5

Extract the full Linux archive into a fresh directory and choose **AKI Megamix**. Keep your current profile and the two local USA cartridges, No Mercy Rev 1 and Revenge. Start with **60 Smooth**, **Interpolation Off** and RT off. Use the ordinary menus for the matchup screens and match rules. The direct launch commands below skip menu steps.

## First matches to play

1. **Konnan vs DDP at Nitro.** Turn DDP to face the turnbuckle and grab him from behind. Try the four directions. Repeat with Konnan on Special and DDP in Danger. Look for successful throws, normal recovery and occasional legitimate reversals. If he still gets the same reversal every time, record the direction, tap or hold, and whether a second human player was defending.
2. **La Parka vs Sting Type 2 at SuperBrawl VIII.** Watch the original overhead lift and guitar motion, the left-hand chair walk and the ring dance. Watch Sting descend with the black bat. Check a rematch with Sting Type 4, then Types 1 or 3 as a control. With DQ on, neither prop should start in hand at the bell. With DQ off, use, drop and pick up each one. Check a normal bat on another wrestler.
3. **WCW British Bulldog vs Goldberg at Halloween Havoc.** Turn Bulldog away from the camera, face the corner and repeat the taunt and rear grab. Look at the back of the neck below the hair in all four attires. Compare Goldberg’s usual taunt with his Special taunt. Try facing both ways. Check the stage name appears once after the backstage walk. Repeat the neck check with Steady RT and with 2× interpolation.
4. **Funaki vs Taka, then Jerry Lawler vs Jim Ross.** Use Superstar Select, change Type where available, confirm, and check both sides of the matchup screen, entrance names, themes, HUD and rematch. Try both former slot partners in a tag or Rumble. Check an existing saved card or Championship save and a CAW in the original Start Game mode.
5. **Visit all six WCW arenas through the selector.** Check Nitro, Halloween Havoc, Souled Out, Bash at the Beach, Starrcade and SuperBrawl VIII. Expect the selected stage behind the live matchup models, the original truss, VS and match text, then one event-specific plate with the actual entrant’s name. Try a long name, skip an entrance, then switch back to RAW in the same session.

## Where the new slots are

From **SUPERSTARS 1** press the button mapped to N64 **L**. The third press reaches DAR.

| Presses | Page | New entries | Attires per entry |
| --- | --- | --- | --- |
| 1 | WWF STAFF | Howard Finkel, Paul Bearer, Michael Cole, Jerry Lawler, Pat Patterson, Gerald Brisco | One each |
| 2 | WWF SUPERSTARS | Funaki, Debra, Jacqueline, Fabulous Moolah | Two each, formerly Types 2 and 4 |

The new entries have individual IDs, biographies and copies of their original shared move lists. This pass does not author ten new movesets. The original records remain readable for old cards and story scripts. The launcher reuses existing media assignments. The Godfather and The Goodfather stay together, as do Kanyon and Mortis. No CAW slots are used.

## Direct entrance checks

Run one command at a time from the extracted folder.

```sh
./NoMercyRecompiled --megamix konnan,ddp,nitro
./NoMercyRecompiled --megamix la-parka,sting:2,superbrawl
./NoMercyRecompiled --megamix bulldog,goldberg,havoc
./NoMercyRecompiled --megamix funaki,taka-michinoku,nitro
```

## Changes and limits

- **Konnan.** The imported heavy rear-corner tracks include a short placeholder pair. Using a different imported counter alongside a No Mercy attack could put the two wrestlers on different motions. Commands 130–139 now use No Mercy’s attack, receiver and counter handling together for this case. Reversals remain enabled. The command tests verify selection and playback data. The repeated reversal report still needs a controller test.
- **Special taunts.** Both Special commands now read their own Revenge assignments. All 126 lead motion comparisons pass across 63 wrestlers. Some original assignments repeat a regular pose. The audit compares animation data, which cannot establish damage, AI or counter odds. The Linux package includes `docs/Test12.5-Move-Audit.csv` and `docs/Test12.5-Move-Summary.md`.
- **Props and models.** La Parka uses Revenge’s original stage keys and No Mercy’s chair walk. The bat comes from the local Revenge cartridge. Bulldog keeps his original face proportions. The short strip behind his jaw now draws from both sides when it folds during a pose. Verify the specific angle that exposed the gap.
- **Broadcast graphics.** The six plates adapt the supplied samples to the original game’s texture limits. The sample names are removed. No Mercy draws the live names in its own font, and SuperBrawl uses the red band from the sample. Each matchup backdrop uses an empty in-game stage capture. The private archive supplies the art. Missing files leave the existing game graphics in place.

WCW championship belts are on the [roadmap](aki-megamix-roadmap.md#wcw-championship-belts--backlog) for a later build.
