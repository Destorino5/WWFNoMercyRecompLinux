# AKI Megamix Test 12

Extract the whole archive into a fresh directory and choose **AKI Megamix**. Keep your existing profile, saves and entrance media. The Linux build uses your local No Mercy USA Rev 1 and Revenge USA cartridges. The ten independent No Mercy alternates are scheduled for Test 12.5.

## One playtest for the combined build

Start with **60 Smooth**, **Interpolation Off** and RT off. Repeat the first entrance with Steady RT and 2× interpolation after checking the baseline.

1. **Check the portraits.** From SUPERSTARS 1 press L past DAR and EWF to Raven’s Flock, nWo Wolfpac, nWo Hollywood and WCW 1998 4. Compare hair edges, shoulder framing and face size in the grid and enlarged selection. Check the four Sting Types. Types 2 and 4 share the Crow photo. Check Buff Bagwell and Scott Norton separately.
2. **La Parka vs Sting Type 2 at SuperBrawl VIII.** Watch the two-handed lift, guitar strum, raised chair, left-hand walk, slide and ring dance. Watch the blue aisle just below the entrance as the camera changes. Skip the next entrance and rematch. In a normal match both should start empty-handed. Turn DQ off, reverse the players and check that the chair and bat can be used, dropped and picked up. Fight back to the stage and return. Check one WWF arena as a control.
3. **Kanyon vs Kevin Nash.** Try each front special, weak and strong rear grabs, a reversal and a rope break. Check both bodies through impact, landing and recovery. Repeat one special with The Rock on the receiving end. British Bulldog’s front special is another useful check. Confirm that a regular throw cannot unexpectedly start a pin or hold.
4. **Konnan vs DDP.** Try all four directions with the opponent facing the turnbuckle. Konnan should no longer use the same neckbreaker for every direction. Some directions still use a compatible No Mercy action. Check DDP’s front special and both running grabs, including a miss.
5. **Goldberg vs Bret Hart.** Check pin exits and submission releases with one CPU player. Try the match with control reversed. Look for unexpected damage, frozen opponents, premature releases or a player who cannot stand back up.
6. **Reuse a player slot.** Try a tag or four-way, a late Royal Rumble entry, an existing Championship save and an ordinary WWF match. The correct names, attires, music and abilities should follow the wrestler. In Start Game, check a normal WWF vs WWF match and one saved CAW.

For a direct entrance check from the extracted folder, run

```sh
./NoMercyRecompiled --megamix la-parka,sting:2,superbrawl
```

If a move looks wrong, record the two wrestlers, who initiated, the direction, the command, whether Special was active and what happened to the other wrestler. A clip through recovery helps distinguish a motion problem from a combat rule problem.

## What changed

- The private Linux package has 22 reworked photo variants for 20 wrestlers across the two nWo pages and Raven’s Flock. Each uses the original menu’s 64 × 64 indexed format. The other pages and the model-based EWF and DAR faces are unchanged.
- SuperBrawl no longer draws a competing red surface over its blue entrance path. Its other signs and the other five WCW venues retain their own material lists.
- La Parka uses the left wrist for the grip and the No Mercy weapon walk in the aisle. The stage gesture and one-arm salute are adapted to his rig. The in-ring dance uses his Revenge motion. The regular match weapon system owns the chair and bat after the bell.
- The game checks the actual command, rule and Revenge motion assignment before changing an animation. The expanded set covers 832 assignments across the roster. Of those, 148 use matching No Mercy tracks and 684 use local Revenge tracks. Players can receive an imported move without being imported themselves.
- The match-local parameter bank now takes 13 verified fields per imported wrestler, including five attack and five defence ratings. This affects combat. The importer leaves saved characters and stock player data alone.

## Reading the audit

The Linux package includes `docs/Test12-Move-Summary.md` and `docs/Test12-Move-Audit.csv`. The CSV has 157 editable commands for each of 63 wrestlers. Command numbers are internal IDs. Multiple commands can select the same move.

| Check | Result |
| --- | ---: |
| Editable command positions | 9,891 |
| Explicit bindings | 8,251 |
| Bindings without a donor motion to compare | 355 |
| Comparable lead tracks | 7,896 |
| Exact lead matches | 7,270 |
| Different lead tracks | 626 |
| Checked positions with both roles matching | 2,520 |

Exact compares the motion stream after the two-byte prefix. A blank receiver means the audit did not compare the second role in that context. Even an exact pair still depends on the host’s contact logic, damage, reversals and recovery. Some held A+B strikes intentionally use existing heavy strikes. The running comparison covers aligned contact, with No Mercy handling the approach, miss and turn. The import retains host rules for unresolved chained throws, pins and submissions, including Goldberg’s front special. No Mercy still controls AI decisions and per-move damage rules. See the [technical notes](../linux/megamix/revenge.md) for how to regenerate the report.
