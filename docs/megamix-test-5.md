# AKI Megamix Test 5

Extract the **whole archive** into a new folder. Run **NoMercyRecompiled** and choose **AKI Megamix**. Keep your existing profile, saves, Revenge import and entrance assignments. A fresh install needs your own No Mercy USA Rev 1 and WCW/nWo Revenge USA cartridges. The previous [4.6.1 guide](megamix-test-4.6.1.md) covers the music fallback and entrance controls.

## First match

Use **60 (Smooth)**, **Interpolation Off** and **RT Off**. From **SUPERSTARS 1**, go back one stable with the button mapped to N64 **L**. Pick DDP in **WCW 1998 1** against The Rock. Use RAW first.

1. Build SPECIAL. Win a strong front grapple and flick the mapped N64 analogue stick. Watch the arm catch, the opponent’s head, the landing, the replay and both recoveries. Try an immediate pin and check that a kick-out returns control.
2. Try a reversal, a grapple near the ropes and a second special after a rematch. Repeat with DDP in the second slot against Kane. Watch for a gap, an opponent floating after impact, a freeze, a missing sound or a move assigned to the wrong player.
3. Check a regular grapple and a stock wrestler’s finisher. Try the corner and Irish whip Cutter variations separately. Only the front special has the new paired tracks.
4. Check DDP’s shirt where the torso arches at the diamond pose. Try Types 1–4. Note whether the background shows through or only the printed design shifts. This remains open.

The special uses the two Revenge motions and their event times. No Mercy still handles damage, spirit, reversals and pin rules. The diagnostic match used a forced command to exercise the pair. The distributed executable uses normal input and requires SPECIAL.

## Controller prompts

Open **Controls**, select the player and edit their controller bindings. Use **Prompts** in the footer to cycle through **Auto**, **Steam**, **Xbox** and **N64**. The preference is saved per player in `button-prompts.cfg`. This changes symbols only. Steam Input can expose an Xbox pad, in which case choose **Steam** for that player. Use Steam Input’s Gamepad layout.

- Check **Random**, the attire buttons, the arrows at the stable name, **Decision** and Instructions. Remap C-up and L to different buttons, then leave and reopen the game screen. Try the new bindings. The first assigned controller binding supplies the glyph.
- Use the second controller, swap player assignments, disconnect and reconnect one pad. Reopen the screen after changing devices. Restart once to check the override persists. Switch to N64 to restore the original artwork.
- Symbols follow the last active attached controller when the game draws a prompt. Previously rendered menu text can persist until the screen is rebuilt. Some diagrams, directional graphics and labels embedded in illustrations retain their original artwork. Nintendo and PlayStation layouts are future work.

## Entrances

| Match | Check |
| --- | --- |
| The Rock vs Triple H on RAW | Watch both boots, knees and the top strand as The Rock climbs, holds the salute and comes down. Skip halfway through on a rematch and inspect the ropes. |
| Triple H with Stephanie on Nitro | Follow both through the turn beyond the guardrails and around the steps. Watch both apron turns before and after the mist. Stephanie should stop on the floor and clap once. Repeat with no manager. |
| Kane and Tazz on SmackDown, then No Mercy | Only RAW and SmackDown have a sloped approach. Check for hovering and sinking where the ramp ends. |
| DDP on Nitro, then a WWF pay-per-view | Check the level aisle, stage handoff and sprint. In Arena, use the bindings for C-left or C-right to change promotion. Try a late Rumble entrant as well. |

Repeat the corner and apron views with **Steady RT** and one run with **2X**. If a rail flashes at the camera cut, note the arena and side. That rendering issue is tracked for the [continuous venue work](aki-megamix-roadmap.md#continuous-stage-aisle-and-ring). An actor walking through a rail or step during the shot is a separate route bug.

## Verification for developers

See the [motion notes](../linux/megamix/revenge.md) and [entrance notes](../linux/megamix/walk.md). After building the Linux target from the source checkout, run the following from its root with the canonical big-endian donor image.

```sh
bash linux/megamix/cutter_test.sh "/path/to/Revenge.z64"
bash linux/megamix/prompts_test.sh
```

The first test calls the generated Rev 1 command selector, paired track reader, descriptors, effects and animation buffers. The second uses SDL virtual controllers with isolated player and binding fixtures. Neither measures hardware RT, real controller firmware or input latency.
