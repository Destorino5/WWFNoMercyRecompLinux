# AKI Megamix Test 4.1

The test for this build is simple. Can you pick DDP the same way you pick Steve Austin, then put him opposite any version of The Rock?

## Getting there

1. Unpack into a fresh directory. Use **Megamix Exhibition** from the launcher, or run `./NoMercyRecompiled --megamix exhibition`. Keep the existing profile. You need your own No Mercy USA Rev 1 and WCW/nWo Revenge USA images.
2. From **Multi Play → Exhibition → Single Match**, pick **1P vs CPU**. Use RAW first. For a second pass, the existing Arena **Z** shortcut still opens Nitro. The new arena list is scheduled for 4.2.
3. On **Superstar Select**, use the usual stable controls. From **SUPERSTARS 1**, press N64 **L** once to wrap to **WCW 1998 1**. With default bindings, L and R use the two triggers or E and R on the keyboard. The old Superstar Z shortcut is gone.
4. Highlight DDP and press **A**. He has one imported outfit. The Rock has four. The full name is **DIAMOND DALLAS PAGE**, the short name is **DDP** and the Revenge billing is 6′5″, 235 lb.
5. Keep your existing [entrance media assignments](megamix-test-4.md#assign-music-and-video). The Godfather and The Goodfather share one roster slot. Types 1 and 3 use Godfather media, types 2 and 4 use The Goodfather media.

## Playtest checklist

Start at 60 (Smooth), interpolation Off, RT off. Keep these settings for the first comparison.

| Check | What to look for |
| --- | --- |
| Stable controls | Rotate in both directions. Check the green highlight, headshot, model and details against a stock page. Try moving into the blank cells. Changing DDP's attire should never cycle through Rock outfits. |
| Back and Random | Confirm DDP, cancel the second choice, switch stables and select again. Try Random repeatedly and back out to Rules. Watch for a stale portrait or a second copy of DDP. |
| DDP first | On RAW, select DDP and The Rock in Type 1. Check the confirmed headshot, matchup, both entrances and HUD. Repeat with Rock Types 2, 3 and 4. |
| DDP second | Choose The Rock first. Test all four outfits on Nitro. Check the correct player gets each look, music and move set. Nitro still shows RAW branding on the native VS screen in this build. |
| Finish a match | Grapple, reverse and pin. Check the winner, rematch, return to selection and start a stock match. Neither opponent should retain DDP's identity. |
| Restart and compare | Check normal Start Game, saved stables, unlocks and CAW capacity. Reopen Exhibition with Steady RT and then 2X. Report any differences with the player order, attire, venue and FPS options. |

## What changed inside the game

The game distinguishes a roster ID, an ordinal used to find records, and a stable position. The host catalogue uses a wider ID for media and gameplay. Keeping these separate lets the original menu handle navigation, cancellation, confirmation, the player frames and the matchup strip.

| Object | Location or value |
| --- | --- |
| DDP catalogue key | `0x57520001` |
| DDP Exhibition ID | `0x0D01` in both the 12-byte participant record and match setup |
| DDP ordinal | `0x66`, after the original and Controller Pak ranges |
| Roster | Twelve original nine-cell stables, followed by a 56-byte WCW row at `0x807C0000` |
| Appearance and command data | An independent 78-byte profile and 216-byte command record beginning at `0x807C0800` |
| Portrait | Virtual file `0x7100` served to the grid and the regular image cache |

The [build hooks](../linux/megamix/roster_patch.py) check the exact US Rev 1 instructions before adapting the generated files. The [roster code](../linux/megamix/roster.cpp) supplies the extra data in temporary Expansion Pak memory. Empty cells use the game's existing empty record. The regular stable table stays in place. The extension is scoped to the private singles exhibition.

An optional local square PNG at `assets/megamix/ddp.png` supplies a transparent headshot. The [encoder](../linux/megamix/portrait.cpp) builds a 64 × 64 indexed texture with 15 opaque colours and a transparent entry. Without that file the game uses the portrait from the local Revenge image. Neither source picture belongs in Git.

The independent ID resolves the outfit conflict. It leaves the [existing skeleton, default behaviour and partial command conversion](../linux/megamix/revenge.md) in place. The arena picker, Nitro branding, RT dimming, entrance cuts, shirt seam and held-object motion are [separate roadmap items](aki-megamix-roadmap.md). This build has one DDP and one Nitro. The numbered entries are reserved for the 4.3 capacity test.

## Results from this build

In an isolated Linux profile with software Vulkan and RT off, all 16 combinations of two player orders, four Rock attires and two arenas kept the expected identities, attire and venue through match loading. Each logged all 111 mapped commands for the correct participant. These runs skipped through entrances to exercise the match setup. Separate runs checked the actual portrait, the fallback image, stable wrapping, cancellation, Random, and both direct match shortcuts.

Unskipped captures also reproduced the brief loss of Tazz's nameplate at the RAW stage cut at 30 and 60. On Nitro the barriers appear at DDP's transition to the aisle. Those are targets for 4.4. A full pin and rematch, long-session stability, hardware RT, 120 FPS and physical controller feel still need playtesting.

## Repeatable checks

From the repository root, run the synthetic roster test without either cartridge. It checks identity, bounds, stock memory, the Random range, preview state and both portrait loading steps.

```sh
c++ -std=c++20 -O2 -DSTB_IMAGE_IMPLEMENTATION linux/megamix/roster.cpp \
    linux/megamix/portrait.cpp linux/megamix/roster_test.cpp -o /tmp/nm-roster
/tmp/nm-roster
bash linux/megamix/media_test.sh
```

The [import tests](../linux/megamix/revenge.md) also compare the action bindings against the two local cartridges. A successful count of 111 bindings includes approximations and does not certify every move or a complete Revenge skeleton.
