# Test 9 · WCW 1998 3 and Bash at the Beach

Extract to a fresh directory and run **NoMercyRecompiled**. Choose **AKI Megamix** with your existing profile. The two cartridge selections, settings and [entrance library](megamix-test-8.1.md) carry over. Start with **60 Smooth**, **Interpolation Off** and RT off. Repeat the entrance checks with **Steady RT**.

## Five checks to start with

1. **Goldberg vs Booker T at Bash at the Beach.** In Exhibition choose a Single Match. Switch Arena to WCW with the mapped C buttons and press Up from Nitro. Check the fourth white label, preview, VS badge and ring print. After the arena fade, two guards should wait at an open side door, let Goldberg through, turn and follow him. Watch the cut to the boardwalk. Look for one GOLDBERG plate, continuous sparks, the close-up and the arm bursts. Listen for the cheer as Booker raises his arms, just before the flames. His ring reaction is separate.
2. **Glacier first.** Watch the full demonstration, then check the first frame of the next walkout. Try a regular opponent and then Kane. Repeat with a skip while the snow is falling. The next entrance should start in its own lighting. Also skip during Goldberg’s corridor shot and check the next entrance and match.
3. **WCW 1998 3.** Press N64 L once from SUPERSTARS 1. Cycle through all four Types for every wrestler, then alternate P1 and CPU. Wrath deliberately looks the same in all four. Check the selection, VS screen, nameplate, ring gear, result and rematch. There should be six wrestlers on the page. The first two pages still have nine and eight. Review DDP, Mortis, a long name and a WWF opponent for one correct name each on the entrance truss.
4. **Bash in play.** Check the flat walk, the hut, palm trees, parasol and boardwalk. When the rules allow it, fight up to the detailed stage and return. Switch back to Souled Out and RAW. Check that the logo, lighting and screen behaviour change with the arena. Try a tag, Royal Rumble and saved PPV. Also try a tournament and a normal Championship selection. Scripted cast and venues stay in place.
5. **Entrances and moves.** Set a video and music override for one newcomer, save and reopen. Check a second wrestler with no assignment. Try Z on stage, the winning theme, a run-in, both running grips, held A+B, corner, Irish whip, ground and special moves. The six newcomers use their Revenge stage motions and salutes with the usual walk and crowd reactions.

These direct exhibition commands work after the game has registered both cartridges.

```sh
./NoMercyRecompiled --megamix goldberg,booker-t,bash-at-the-beach
./NoMercyRecompiled --megamix glacier,yuji-nagata,bash-at-the-beach
./NoMercyRecompiled --megamix larry-zbyszko,barbarian,nitro
./NoMercyRecompiled --megamix wrath,la-parka,souled-out
./NoMercyRecompiled --megamix stevie-ray,ddp,havoc
```

## Moves to review

Revenge leaves both running grapple pairs empty for these six. The choices below are inferred. The return from an Irish whip is a separate command. Held A+B uses a heavy strike. The final column counts identical lead motion streams out of 131 command assignments for that wrestler, excluding the four-byte motion header and before private substitutions.

| Wrestler | Front running grab | Rear running grab | Matching streams |
| --- | --- | --- | --- |
| Yuji Nagata | Sambo suplex | Release German | 88 |
| Larry Zbyszko | Running DDT | Bulldog | 99 |
| The Barbarian | T-bone suplex | Release German | 95 |
| Wrath | T-bone suplex | Release German | 98 |
| La Parka | Headscissors | Bulldog | 100 |
| Stevie Ray | Sambo suplex | Face crusher | 98 |

Across the page, 578 of 786 lead streams match. The remaining assignments use compatible No Mercy actions or defaults. Contact, damage, transitions and the opponent’s reaction still need playtesting even when the lead motion matches. The launcher gives all six their own WCW 1998 assignments. The private build keeps the supplied photos for pages one and two. Page three uses cartridge faces pending the next photo batch.

## Implementation notes

- Page boundaries keep empty cells on their original page. Persistent IDs and the twenty old capacity-test Nitro numbers stay reserved. Bash uses event 33. A shared event table supplies the menu label, preview tiles, card badge, name and direct-match key. The close-up set and distant geometry are read from the Revenge cartridge. The original arena loader and match rules still own the transition between stage and ringside.
- Goldberg’s solo sequence reads the native No Mercy corridor, opens the door leaves and draws two guards built from Create a Wrestler pieces, including Boss Man (old) shirts. They use the game’s walk cycle. The shot uses temporary display lists and separate texture storage. It consumes no manager, CAW or opponent slot. The camera still cuts from the hall to the arena. The stock-effects override skips the escort.
- The game draws its normal entrance truss and one name. Goldberg’s backstage time is excluded from its clock. Glacier releases his three light channels on exit, skip and entrant changes, provided another cue has not already changed them. Booker requests the native crowd cheer eight game ticks before the flame sound.
- During an entrance, the renderer limits how long queued frames can be discarded while it falls behind. The existing checks for unfinished layers and empty swapchains still apply. This targets a frozen picture while game time and sound continue. It does not set a new frame rate.
- The Linux playthrough used software Vulkan with RT off and a dummy audio device. The audio trace verified a new crowd voice for Booker. Check its volume against a real theme, RT lighting, controller behaviour and frame pacing on your hardware.
