# AKI Megamix Test 12.6

Keep your existing profile. Replace the whole Mac app or extract the Linux archive to a new directory. Both builds use your existing cartridge imports, saves and entrance assignments.

## Start with Entrances on Mac

1. Open **Entrances** with your current video assigned. Scroll down and back, try **Next** and **Previous**, then click **Assigned only**. Check the filename and hover for the full path.
2. Click a video slot. Cancel the file sheet and check that you can keep browsing. Choose a local clip, save, reopen and repeat. The original file should stay where it is.
3. Try AltTab with the launcher window visible and another application in front. Repeat inside a match, then after switching between fullscreen and windowed play. Look for the game window, thumbnail and recent-use ordering.
4. Quit once from the launcher and once after a match. Check for the macOS unexpected-quit alert. If the app stalls, use **Sample Process** in Activity Monitor while it is still stuck. Keep the latest NoMercyRecompiled.log before relaunching. It can contain local filenames.

## Superstar Select

Use the usual page controls to move right from Superstars 5, then move back again. Check the stable list too. Use **AKI Megamix** for the new layout.

| Page | What to look for on a standard profile |
| --- | --- |
| Superstars 6 | Funaki, Howard Finkel, Paul Bearer, Michael Cole, Jerry Lawler, Pat Patterson and Gerald Brisco |
| Ladies | The original seven, then Jacqueline and Debra |
| Hidden 1 | The original seven, then The Fabulous Moolah |
| EWF and DAR | Two separate pages of six, reached going left from Superstars 1 through DAR and EWF |

Try Funaki vs Taka and Lawler vs Jim Ross, then return to selection and change attire. Verify the right person on both sides of a saved card. Their individual movesets remain future work. **Start Game** should still show the original pages.

## WCW matches

1. **British Bulldog vs Goldberg at Halloween Havoc.** Watch the flat bat nameplate and both short and long names. Turn Bulldog away from the camera. Taunt, grapple, take a hit and bend forward. Look for gaps or a dark wedge at the nape. Repeat with another outfit.
2. **All six WCW venues.** Press A as soon as the matchup appears, then repeat after a pause. Look at the background until it fades completely. The WCW stage should stay visible throughout. Check a rematch and a saved PPV.
3. **Return to Raw.** Check the Raw graphic, nameplate and entrance. Check that neither the WCW backdrop nor an imported wrestler follows into a stock match.

## Implementation notes

The selector reads private copies of Ladies and Hidden 1, with the new entries appended. The existing stable numbers, wrestler IDs and save records stay in place. If a customised stable has no space, the extra names use available cells in Superstars 6. A further page appears only if both target stables were already full. The original EWF and DAR indices stay intact.

The same 40 stage textures remain available during the matchup and the transition screens. To convert the flat Havoc plate locally, crop the supplied 1280×720 clip at 3.25 seconds to 960×220 from (160, 440). Run the plates tool with `--havoc-frame crop.png havoc.plate`. The game still draws the wrestler's name and the fade.

Bulldog uses the upper chest joint to close the eight-point opening at the base of the neck. The collar draws only its outward faces. All four outfits retain the original head, ring of seam vertices, hair and combat poses.
