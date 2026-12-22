# Test 8.1 · WCW fixes and Goldberg’s escort

Extract the archive to a fresh folder, keep the existing profile and select **AKI Megamix**. This build uses the same two local USA cartridges and saves as Test 8. Start at **60 Smooth** with **Interpolation Off**. There are no new roster slots or venues in this update.

## Keep the entrance library safe

Choose **Entrances**, switch **Copy to profile** on, then select **Save & close**. It starts off so that upgrading alone never initiates a large copy. This first save includes existing assignments. Later saves include newly assigned local files. Keep the source files in place until the save finishes.

- The usual location is `~/.config/NoMercyRecompiled/megamix/media/library/`. Run `./NoMercyRecompiled --config-dir` to check a different profile. Back up the whole `megamix` folder, including `entrances.json` and `downloads`.
- Files already in the profile stay in place. Each distinct external source gets a private folder, so two different files named `theme.mp4` can coexist. Saving a shared file once preserves the assignment for each wrestler.
- Hover over **Shared** to see who uses that path. The launcher allows deliberate sharing. The **Music override** column takes priority over a video’s audio.
- A missing source keeps its old path. The launcher stays open and flags **Missing** so you can reassign it. On a copy error the old configuration remains active. Back or Escape during copying requests cancellation.
- After saving, reopen **Entrances** and check the paths. Rename one source temporarily, restart and check playback before tidying Downloads. Switching copying off affects future assignments. Clearing a row leaves its files on disk.

## What to play

1. **Arena sound.** Switch RAW → Nitro → RAW without moving down first. Move down and back on each list. Repeat with both cursors on their first rows. Listen for one click per turn.
2. **Mortis vs Kanyon.** On WCW 1998 2 choose Types 2 and 1. Check the names, outfits and videos on both sides, including the fade after pressing A. Swap sides and use Types 3 and 4. Mortis uses Types 2 and 4. Kanyon uses 1 and 3. They keep one slot with separate media.
3. **Other imports.** Check Disco Inferno, British Bulldog, Van Hammer and Kanyon from idle through a complete preview taunt. Look under the chin and at the elbows, hips and knees. Try a tag match with four different Types. Recheck DDP at the top of the diamond pose.
4. **Glacier at Souled Out.** Look at his feet as the camera widens, the near ring edge as he steps in and his head on the ropes. He should look across the crowd. Compare the same view with Steady RT, then 2× interpolation. Check snow, ropes, signs and other foreground objects. The light show includes flashing effects.
5. **Booker T vs Goldberg at Halloween Havoc.** Watch for subtle movement while the flames continue and a crowd response just after ignition. Check that the ring cheer is separate. Goldberg gets a five-second service corridor shot with two guards. The camera cuts on his stride to the regular stage approach. Check for a clean cut, normal pyro and no leftover guards.
6. **Skip and repeat.** Skip during the corridor, during the stage walk and during Glacier’s demonstration on separate runs. Check the next entrance and match. Try Goldberg as player one and as player two. Keep a stock match with a manager as a control.

For a direct exhibition, run one of these from the extracted folder.

```sh
./NoMercyRecompiled --megamix glacier,kanyon,souled-out
./NoMercyRecompiled --megamix booker-t,goldberg,havoc
./NoMercyRecompiled --megamix goldberg,booker-t,souled-out
```

## Engine changes and limits

The Revenge and No Mercy USA cartridges have identical joint tables across all 20 entries. The importer keeps the existing animation solver and uses the donor’s joint ownership for shared vertices. It now joins lighting across coincident borders and tapers the baked shadow under the jaw using the original palette. This preserves the game’s angular shapes. The change does not add physical collision between individual limbs.

The renderer gives opaque perspective geometry a common depth buffer during selection and entrances when the game provides none. Screen-space graphics and translucent effects retain their original drawing order. Crowd art baked into a flat background still has no individual depth. The wide entrance camera also stays inside the available sightlines. Gameplay, stage and ring still use their existing spaces. To isolate the depth change for a comparison, launch once with `NM_PAINTERS_ORDER=1`.

The escorts use separate meshes and offsets in the walk cycle. The corridor belongs to the entrance sequence. It is not a playable backstage room. Solo entrances keep the normal stage and ring timing after the cut. The stock-effects override skips the escort.
