# AKI Megamix Test 4.4

This is a temporary capacity test on the experimental branch. It has **50 DDPs in total**, **20 Nitros in total** and a separate **40-person CPU Rumble**. Each numbered entry has its own identity. DDPs share the same four outfits, portrait, moves and entrance media. The Nitros share the same set, preview and match logo. This checks how many records the game can address. Memory use with 70 distinct sets of artwork will be a separate test.

## Getting started

Extract the entire archive into a new folder. Keep your existing profile, settings, media and ROM imports. Start **NoMercyRecompiled**. The launcher can request the No Mercy USA Rev 1 and Revenge USA images if they are missing. Use `./NoMercyRecompiled --config-dir` to locate the profile.

- **AKI Megamix** opens the normal menus with the additional stables and arena list. Regular matches keep their normal rules.
- **DDP Rumble / 40 CPU** starts a CPU Watch match directly on Nitro. The first four wrestlers are DDP 01–04, with 05–40 queued and Types 1–4 rotating. This is the only launch option with the strike rule. The command-line equivalent is `./NoMercyRecompiled --megamix ddp-rumble`.
- **Start Game** uses the regular roster and save. Megamix uses the profile's separate `saves/aki-megamix/` folder. Back up that folder before saving a new season or event with temporary IDs. Keep long-running careers on the original DDP 01. Future builds will retire the extra numbered entries.

## Playtest checklist

1. **Timing.** Start at **60 (Smooth)** with **Interpolation Off** and **RT Off**. Press F9. Watch the first menu, arena selection, entrances and a match for at least ten seconds each. Look for roughly 60 presented FPS after loading. The Game counter can still say 30 Hz. Repeat with your usual RT settings and try 2X on a high-refresh display.
2. **Championship.** Continue the heavyweight story in Chapter 2, Rebellion. Check DDP's jeans, chest and chin as he raises the mic and turns. Watch the first few characters of each line. They should type inside the bubble without a sideways jump. Try skipping the entrance and letting it finish. Check that The Rock appears as himself and the tag match begins.
3. **Arenas.** Enter Arena from a fresh Exhibition. Expect **WWF** and the unlocked stock rows. Either mapped N64 **C-left** or **C-right** switches to **WCW**. Use Up and Down to scroll. Check 01 ↔ 20 wrap, the 10 ↔ 11 boundary, the end stops of the scrollbar, returning to the other list and coming back from Rules. Confirm 20 and check the Nitro matchup logo, flat aisle and 3D stage. Start a WWF match and check that the original branding returns.
4. **Roster.** On Superstar Select use the usual stable buttons. N64 **L** from **SUPERSTARS 1** goes straight to **WCW 1998 6**. Pages 1–5 hold nine entries each. The last holds 46–50. Try the four empty cells, Back, Random and Type changes. Book 50 vs 01 and 09 vs 10. Check both numbers at selection, matchup, HUD, results and rematch. Try a tag with The Rock, a CAW and two DDPs. Check Pay Per View with Nitro 20 and a stock event separately.
5. **Rumble.** Launch **DDP Rumble / 40 CPU**. A landed strike should eliminate its target. A miss or ordinary grapple should not trigger the extra rule. Native Rumble eliminations still count. The game handles the exit, so a struck wrestler can stay visible briefly. Watch the slots refill, especially 09 → 10 and 31 → 32, and check that 40 arrives and a winner is declared. DDP 41–50 are available in the menus for separate testing. Launch a regular Rumble through **AKI Megamix** and check the first punch does not eliminate a healthy wrestler.

If something breaks, record the **first wrong number**, the preceding selection or elimination, the Type and whether you used the launcher shortcut. The original portrait, Titantron mapping and venue art are intentionally shared.

## If the counter still reads 20 FPS

In the previous timing trace the median was 19.6 FPS for both 30 and 60 Hz sources. At 60 Hz the optional Vulkan wait for an earlier presentation took about 49.8 ms per completed frame. The graphics fence took about 0.2 ms. Linux now omits that extra wait by default. The swapchain still acquires images and waits on its rendering fences. No settings reset is needed.

From a terminal in the game folder, run the following command and choose **AKI Megamix**. Spend ten seconds each in a menu and a match, then quit.

```sh
WCW_HFR_LOG=1 ./NoMercyRecompiled 2>&1 | grep --line-buffered '^\[timing\]' > "$HOME/no-mercy-fps-44.log"
```

The new log should show `presentWait=0` and a near-zero `wait` value. If the slowdown remains, share that file. For comparison only, `WCW_PRESENT_WAIT=1 ./NoMercyRecompiled` restores the previous wait on devices that support it.

## Implementation notes

- Championship now refreshes matrices needed by visible imported meshes even when the game culls the joint's own draw. When both face and chest are visible in the same story draw group, the importer ensures the chest is drawn first. The renderer keeps dialogue centred as one composition while the game types each line.
- The roster uses IDs `0x0D01–0x0D32` and menu ordinals `0x66–0x97`. Profiles have separate 78-byte biographies and 216-byte command records. The existing DDP conversion still maps 111 commands and retains template behaviour elsewhere.
- The arena menu reuses the game's ten row objects. WCW scrolls that window over twenty entries. The game resolves the selected event before indexing the original layout tables. The arena list split is intended to remain after the numbered test records are retired.
- Only the dedicated card enables the strike hook. It checks the live Rumble participants and hands the struck actor to the game's elimination manager. The stock queue, replacement logic and match ending remain in charge.
