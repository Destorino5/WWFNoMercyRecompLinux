# AKI Megamix Test 4 for Linux

**Start with DDP vs The Rock at Nitro.** Use 60 (Smooth), Interpolation Off and RT Off for the first run. Try Steady RT and 2X separately once both entrances and a rematch work. This build keeps the original Exhibition menus and adds selectable WCW pages to singles matches.

## Play a match

1. Extract the archive into its own folder and run `NoMercyRecompiled` in Desktop Mode. Keep the same profile as Test 3. On a new profile, load your No Mercy USA Rev 1 image first.
2. Choose **Megamix Exhibition**. If asked, select your WCW/nWo Revenge USA image or its ZIP. The game validates it locally. At the title screen go to **Multi Play → Exhibition → Single Match**, then pick **1P vs CPU**.
3. On **Arena**, press the mapped N64 **Z** button. The defaults are **left stick click** on the controller and **Q** on the keyboard. Up from RAW also opens the extra page. Confirm **Monday Nitro** with the usual select button. Use Z or Back to leave the WCW page without selecting it.
4. After Rules, on **Superstar Select**, press **Z** to see **WCW 1998 1**. Confirm **Diamond Dallas Page**. Choose The Rock from the regular roster for the other participant. Only one DDP can be selected. To play the reverse matchup, pick The Rock first and open WCW on the opponent's turn.
5. The launcher's **Start Game** still uses the original save. Both quick exhibitions remain available. Check that the Quick Match testing mod is off if the title screen is skipped.

For Steam Gaming Mode, use a Gamepad layout. Remove `--start` to reach the launcher or use `--megamix exhibition` to go to the game with the WCW pages enabled. Direct match shortcuts also work.

```sh
./NoMercyRecompiled --megamix ddp,rock,raw
./NoMercyRecompiled --megamix rock,ddp,nitro
./NoMercyRecompiled --megamix kane,rock,raw
./NoMercyRecompiled --megamix raw
```

## Assign music and video

1. Choose **Entrances** from the launcher. **Scan folder** searches subfolders for local video and music. No file is moved or copied. Keep the originals accessible to the game and ensure `ffmpeg` is on its PATH. Use Desktop Mode for file dialogs.
2. Inspect the proposed assignments. **Review** shows unresolved files one at a time. Click the matching video or music cell to assign the displayed file, or skip it. A rescan keeps occupied slots. Competing candidates, a filename containing two wrestlers and an ambiguous era stay available for review.
3. Type a name or year to search. Use the wheel, Page Up/Down or the page buttons. **Assigned only** filters the list. Hover for the full path. Click a cell to choose a replacement or **×** to clear it. **Save & close** applies changes. **Discard** or Escape leaves the saved assignments alone.
4. Try `Kane 2000.mp4`, `The Rock.flac`, `Jericho 2000.mp4` and `Jericho 1998.webm`. The two Jericho profiles are distinct. WCW Jericho is a media reservation for a future import. A plain `Jericho.mp4` needs review.
5. An assigned music file takes priority over embedded audio. A silent video keeps the game's music. Use **The Rock (WWF 2000)** to supply his theme and video. RAW can show the movie on the stage and full screen. Nitro has a static sign and plays audio only. Individual entrances depend on the game's original match and team settings.

The list contains 64 stock IDs, 11 additional named attire identities, DDP and the WCW Jericho reservation. It does not unlock hidden wrestlers or create extra CAWs. See [local media formats and fallback behaviour](../linux/megamix/media.md).

## Essential tests

| Check | Expected result |
| --- | --- |
| Cold start twice | Save 60 (Smooth) + Off, exit the entire launcher and start again twice without toggling settings. F9 shows Smooth 60 and Off. In a steady match look for about 30 game ticks and 60 poses per second. |
| Cancel and reselect | Back out of both WCW pages, pick RAW and two regular wrestlers. Reopen Exhibition, choose Nitro and then DDP. The correct selection follows each participant. |
| DDP vs The Rock, Nitro | Let both walk out. DDP should start sprinting immediately after the diamond taunt, on level ground. No video. Check his chest, head, identity and HUD. Both players must keep their own face and attire. |
| The Rock vs DDP, RAW | Reverse the order. Grapple, reverse, run the ropes, try each special, pin and rematch. Watch for swaps in move, model, music and name. Check The Rock's entrance and that he retains his own moves. Compare against two stock wrestlers. |
| Kane and Tazz, RAW | With a working Kane video, expect stage at 0–2 seconds, full screen at 2–8, stage again and ignition at about 12 seconds of audio. Check the Titantron, stage sound, post fire, Tazz's explosion, boots on the slope and cuts to the slide and ring. Try skipping each segment. |
| Media recovery | Save different files for both Jerichos, restart and search again. Test a separate music file, a silent clip and a moved file. The launcher flags missing paths. Clearing a path must keep the file. |
| Rendering | Repeat the same RAW entrance with Steady RT, then enable 2X. Check for missing layers, flashes, crowd jumps and changes in match speed. Compare 1440p fullscreen against Test 3. |
| Isolation | Quit, launch Start Game, and check your saves, CAWs, stables, default Rock and RAW. WCW pages belong only to Megamix Exhibition. |

F9 toggles the live display. The **FPS** button under Entrances saves the startup preference. FPS and milliseconds are the recent presentation rate and its average interval. The game and pose counters appear during sampled scenes. Early shots and menus may use renderer interpolation even with the extra 2X option off. A skipped pose can lower the measured rate. The indicator for RT reports renderer activity.

For an issue, report the card, order, venue, RT preset, FPS options and time in the entrance. Include the F9 overlay in a recording if possible. A short log can be collected with the following command.

```sh
WCW_HFR_LOG=1 ./NoMercyRecompiled --megamix rock,ddp,nitro >test4.log 2>&1
```

## Implementation and limits

- The game still sees valid temporary match records. Host-side flags track the extra pages, DDP and Nitro. The match builder uses The Rock as a skeleton and default command template for DDP. Guest names are applied at the common setup return. DDP's 20-part model and 111 action bindings are local to his side. The extra page is a virtual stable in Exhibition. It does not add a stock stable in the SmackDown Mall editor.
- The [DDP importer](../linux/megamix/revenge.md) still uses native move behaviour and some approximate animations. The front special uses the ¾ Turn Neckbreaker. The exact Revenge paired Diamond Cutter is a separate test. The Rock uses his original No Mercy entrance profile with the extended solo walk and a shared slide. His local music and video are optional.
- [Nitro](../linux/megamix/nitro.md) uses the RAW collision layout with the imported appearance. Extended solo walks target RAW and Nitro. Other layouts, team entrances, title modes and four-player imports remain outside this test.
- [Entrance timing](../linux/megamix/walk.md) uses the audio playhead for Kane. Missing media keeps his original sequence. A bounded adjustment follows the ankle tracks on the RAW slope. Both the pose sampler and renderer receive camera cut markers. Foot contact and single-frame glitches need a hardware check.
- Run `./NoMercyRecompiled --config-dir` to find the active profile. `megamix/entrances.json` contains local paths. `megamix/media/` still supplies legacy clips. `megamix/wcw.revenge.us.z64` is the validated local donor. Exhibition writes to `saves/aki-megamix/`. Keep these files private.

[Development roadmap](aki-megamix-roadmap.md) · [Previous playtest](megamix-test-3.md)
