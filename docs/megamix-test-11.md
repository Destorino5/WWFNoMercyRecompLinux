# Test 11 · The final five Revenge groups and SuperBrawl VIII

Extract the whole archive into a fresh folder. Run **NoMercyRecompiled** and choose **AKI Megamix**. Keep your existing profile, ROM selections and entrance assignments. Start with **60 Smooth**, **Interpolation Off** and RT off. Repeat the cable entrance with **Steady RT**.

## First checks

1. **Sting vs La Parka at SuperBrawl VIII.** From SUPERSTARS 1 use L to cycle back through DAR, EWF and Raven’s Flock to nWo Wolfpac. Select Sting Type 2 or 4 and La Parka from WCW 1998 3. Under WCW choose the sixth venue. Watch the empty entrance way, the camera cut, the cable, the bat, the landing and the cable retracting. Watch La Parka’s left hand, on your right as he faces you. The chair should move with his hand and clear his body during the walk.
2. **Check the bell.** With DQ on, both should start empty-handed. Turn DQ off and repeat with positions reversed. Swing, drop and pick up both weapons. Skip one entrance and rematch. Try Sting Types 1 and 3 for a normal walk and no bat. Switch to an unrelated pair and check that neither weapon carries over.
3. **Listen to Booker T on Nitro.** Keep your usual theme and volume settings for the first run. Listen for a distinct crowd rise as his arms go up and the music dips. His in-ring cheer comes later. Repeat with the built-in music if the stage reaction is still buried. Skip during the pose and check that the next entrance starts at full volume.
4. **Check the nWo defaults.** In **Entrances** search for **nWo**. Give **nWo White** and **nWo Red** different tracks. Choose **Save & close**. Try Hall vs Nash, then give Sting his own music and video. Both groups should keep their defaults. Clear only Sting’s music and his video should play over Red’s music. Check again after restarting.
5. **Check portraits and identity.** Cycle Juventud’s Types in WCW 1998 4. Types 1 and 3 should be unmasked, 2 and 4 masked. Check all four Sting pictures, including the shared black-and-white portrait for Types 2 and 4. Confirm the costume you chose survives the VS screen and the bell. Compare EWF and DAR faces with their models.
6. **Test the roster under load.** Try a four-way with The Giant, Dr. Frank, Lodi and Han Zo Mon. Use a tag match, a Rumble with late entrants and a Championship save and reload. Check individual portraits, names, entrance themes and finishers. Revisit an older Megamix save and a stock WWF match.
7. **Check the venue.** Look for the plain canvas, blue apron and static SuperBrawl signs. Fight up to the detailed stage and back. Switch to Starrcade and check its four video panels, then return to a WWF venue.

For a quick visual check from the game directory, run the following command. Use the regular menus to change the DQ rule.

```sh
./NoMercyRecompiled --megamix sting:2,la-parka,superbrawl
```

## Roster

All 63 main Revenge records now have entries across nine pages. The 32 new entries use the same selectors and media library as the first four WCW pages. The group rows in the launcher consume no roster slots.

| Page | Wrestlers | Shared theme |
| --- | --- | --- |
| nWo Hollywood | Hollywood Hogan, The Giant, Brian Adams, Scott Hall, Scott Norton, Buff Bagwell, Eric Bischoff, Scott Steiner, Curt Hennig | nWo White |
| nWo Wolfpac | Kevin Nash, Sting, Lex Luger, Macho Man, Konnan | nWo Red |
| Raven’s Flock | Raven, Lodi, Riggs, Sick Boy, Reese, Kidman | Individual |
| EWF | AKI Man, Shogun, Executioner, Dr. Frank, Jekel, Maya Inca Boy | Individual |
| DAR | Hawk Hana, Kim Chee, Dake Ken, Brickowski, Ming Chee, Han Zo Mon | Individual |

The private build uses the supplied photos. EWF and DAR use faces generated from the imported models. The public source contains the conversion and selection logic. It reads game data from the two local cartridges.

## Scope and remaining checks

- The cable sequence applies to **solo** walkouts. Simultaneous group entrances keep their standard choreography. Opening weapons use the match’s DQ rule and the game’s weapon allocation. They only apply to starting participants.
- The importer routes 131 command positions per new wrestler. Test front and rear running grabs with Buff Bagwell, Sting, Macho Man and Kidman first. Check the defender’s animation, reversals, release and recovery. Empty running slots use inferred actions. Held A+B follows the existing heavy strike rule. Other commands can use the closest available No Mercy motion. Damage, AI choices and every paired action still need playtesting.
- Booker’s stage response uses the game’s crowd sample. During the raised-arm pose the game lowers the backing track, raises the crowd voice and restores both levels. It leaves the flames audible. How well this cuts through an individual theme needs a listening check.
