# AKI Megamix Test 6

Extract the complete archive into a fresh directory. Start **NoMercyRecompiled** and choose **AKI Megamix**. Keep the same profile, controller mappings, local music, videos and Revenge import. Start with **60 (Smooth)**, **Interpolation Off**, RT off. Repeat the demanding entrances with **Steady RT**. Use 2× last.

## A quick first pass

1. **Arena** — Use the Steam Controller in Gamepad mode. Check the two symbols beside both **WWF** and **WCW**. They should follow the first controller bindings for C-left and C-right. Swap the bindings, revisit the chooser and try both directions. Try the Xbox pad, then switch **Controls → Prompts** to **N64** to restore the yellow arrows. Check that the brand lettering stays intact.
2. **Tazz vs Kane on RAW** — Watch a full entrance. Expect slowly building smoke, silence from the smoke jets, one central explosion at about 10.5 seconds, a gap opening in the bank and residual smoke around the walkout. The track and crowd should keep playing. Check the light from the blast with RT. Kane keeps his own 12-second music cue, top-rope entry, post flames and fade to normal. Skip midway through the smoke on a rematch and check that Kane starts clean.
3. **DDP vs The Rock on Nitro** — Check the shirt during the diamond pose and the three white charges. Watch the climb, both boots on the two middle strands, the top rope in front of the legs and the descent. Skip during the salute, then check that both ropes have reset for the match. Swap the two players and repeat on RAW.
4. **DDP in the match** — Check the front special, the special against a running opponent after an Irish whip and the special against an opponent in the corner. Then run DDP into a facing opponent and grapple. Try the same from behind. Check a miss, a counter, a replay, both recoveries and an immediate pin attempt. Confirm The Rock still has his own moves after a rematch.

## Every factory pyro assignment

The Rev 1 factory table has **six distinct stage patterns** across 26 attire records. All six have a roster example. A complete check needs the eight names below because two are alternate attires and three use the same pattern.

| Select | Create a Wrestler setting | Look for |
| --- | --- | --- |
| Kane, any Type | Music **KANE** | Stage flames. Kane's ring-post salute belongs to his extended entrance. |
| Tazz, any Type | Music **TAZZ** | Silent build, single explosion, displaced smoke and haze |
| Chris Jericho, any Type | Video **JERICHO** | White burst. This reel takes priority over music. |
| D-Von Dudley, any Type | Music **DUDLEY BOYZ** | Three staggered groups, including aisle sparks where the set has room |
| Buh Buh Ray Dudley, any Type | Music **DUDLEY BOYZ** | Same sequence, including when he enters second |
| Howard Finkel, Earl Hebner Type 2 | Music **ORIGINAL2** | Gold fan |
| Paul Bearer, Earl Hebner Type 3 | Music **ORIGINAL3** | Staggered Dudley sequence |
| Andre the Giant, any Type | Music **ORIGINAL7** | Silver fan late in the opening shot |

Use **Video → None** to isolate the music rows. Pick an unrelated music theme and **Video → JERICHO** to isolate the reel. Return to **None** and an ordinary theme to check that the effect clears. Local media can replace the sound or picture while the saved in-game choices still drive the cue. DDP's triple blast remains a separate Revenge entrance.

### Temporary created wrestlers

The three generic music choices have blank test wrestlers. Each command starts a private singles match. Run one at a time in the extracted directory. No existing creation or saved wrestler is required. These guests exist for that card and its rematches.

```sh
./NoMercyRecompiled --megamix original2,original3,raw
./NoMercyRecompiled --megamix original7,chris-jericho,raw
```

For a flat aisle, change the last word to `nitro` with Revenge installed. Also check Royal Rumble's narrow stage and one smaller set in normal Megamix. Use `NM_PYRO_STOCK=1` for an original-effects comparison. Leave that variable unset for the new effects.

## Additional move checks

- Try a weak headbutt, a scoop slam, front and rear grapples, the abdominal stretch through to escape or rope break, pump handle suplex, reverse suplex and pendulum backbreaker.
- Try a superplex and a double underhook suplex. Turn the opponent away at the corner and try both grapple strengths and a reversal. Check orientation after landing.
- Check strike counters, the roll and the crouching taunt. Repeat a short match with DDP in P2. Confirm no other player inherits a DDP action.
- No Mercy still decides damage, spirit, pins, submissions and reversals. The imported animations have their own lengths, releases, effects and recovery markers. The Irish whip and front corner specials already match both Revenge pose streams. They remain in the standard game path.

## Scope of verification

Both cartridges were checked locally. The test exercises every default outfit and every changed action route against the generated Rev 1 command and animation readers. A separate instrumented match exercised the headbutt and front grapple with forced inputs. The CPU initiated the running Cutter during that match, including a replay and recovery. No input overrides ship in this build.

The Vulkan captures used software rendering. They do not establish 1440p performance or RTX light behaviour. Report venue, wrestler, attire, RT setting and whether the issue survives a rematch. For DDP, include who was running, which way the opponent faced and whether SPECIAL was active.

See [move conversion](../linux/megamix/revenge.md), [entrance timing](../linux/megamix/walk.md) and [pyro rendering](../linux/megamix/pyro.md).
