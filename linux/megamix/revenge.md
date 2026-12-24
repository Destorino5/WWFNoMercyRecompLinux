# DDP donor import

The import uses all four of Diamond Dallas Page's Revenge outfits and a partial gameplay conversion in the Megamix profile. His catalogue key is `0x57520001`. Since [Test 4.1](../../docs/megamix-test-4.1.md), Superstar Select uses wrestler ID `0x0D01` and ordinal `0x66` for DDP. The game constructs his rig from a separate profile seeded with wrestler 1's body parameters and command defaults. The Rock keeps his original ID, profiles and all four selectable attires. No stock roster record, animation table or CAW slot is replaced.

[Test 4.4](../../docs/megamix-test-4.4.md) exercised 50 independent IDs. Test 4.5 exposes a single entry and reserves the old range `0x0D01–0x0D32` for saved events. The previous IDs and ordinals resolve to DDP’s current profile. The first ID and all four attire choices remain unchanged.

## Attire and preview

Test 8.1 reserves four independent 78-byte biographies per imported slot. Both guest biography lookups take the selected Type. A per-actor snapshot carries the choice across the VS fade until the matching live outfit store. A later substitution or Rumble entry uses the new live value.

The test compares the 80 bytes at NW2E `0x313C0` and NW4E Rev 1 `0x48AD0`. The 20 pivots, parent links and solve order agree. Join normals across shared positions on the same joint and preserve the sharp chin. For the mirrored 64×32 throat material, soften the last rows of the baked shadow toward the adjacent skin colour using the original CI4 palette.

The USA Revenge outfit table at `0x37310` contains four records per wrestler. The importer follows the one-based kit numbers, resolves the two clothing colour channels against palette file `0A51` and keeps each completed outfit on its own page. Types 1 and 3 use the same kit with different waist colours. Type 2 has the blue diamond print familiar from 4.2. Type 4 has the alternate DDP shirt and dark trousers. The preview takes its Type from the model request. The entrance and match take it from the active competitor. A tag match can draw all four at once.

The US Rev 1 preview at `0x8011BB4C` rolls one of three taunt commands. DDP uses Revenge motion `1D36` for E3, E4 and E5. The intervals and random draws are unchanged. Other wrestlers keep their normal choices.

## Test 12 roster audit

The roster contains 63 people. For each of the 157 editable commands, the test checks the legal US rule and the damage row, then compares each available source lead stream to the selected playback data after the two-byte prefix. Paired checks cover selected front, rear, running, counter and turnbuckle contexts. The CSV separates missing donor assignments, default rules, standard walk, matching US clips, local donor tracks and substitutions. Rows are command assignments, so repeated commands and different people can use the same clip.

From this directory, supply local cartridge images in big-endian order. The last command also needs the generated Linux build.

```sh
clang++ -std=c++20 -O1 -I.. revenge.cpp revenge_test.cpp -o /tmp/megamix-audit
/tmp/megamix-audit "$REVENGE_Z64" "$NOMERCY_Z64" Test12-Move-Audit.csv
bash cutter_test.sh "$REVENGE_Z64"
```

The importer resolves the keys in `action_routes.inc` as it reads each person's move bank. A shared clip in `shared_actions.inc` must match the checked roles. Otherwise the approved motion pair or single role in `action_pairs.inc` is loaded from a local supplier. At playback, the command owner and original US rule must still agree. The four rear corner directions have separate source indices even when the host shares a rule. The extra pairs occupy the existing private action space and skip the controller tile when writing timed events.

At 8013D5FC, after host command generation, the importer applies 13 verified parameters to the active player's 64-byte bank. Donor offsets 4, 0, 5–14 and 24 map to host offsets 0, 2, 10–19 and 21. These cover the three-way selector, a damage factor, ten attack and defence ratings and physical class. The test checks every byte and unchanged stock memory. The 279 donor damage rows of 24 bytes cannot be copied onto US rules of 36 bytes. The importer retains No Mercy's individual combat rules, recovery logic and CPU decisions.

## What the original Test 6 DDP count means

A complete Test 6 load reports `[megamix] DDP P1 129/129 actions` with DDP in the first slot. This is a count of bound commands. Some controls share an attack.

- 104 commands have a No Mercy lead motion with an identical pose stream after the four-byte header. For the Irish whip special, the opener 1765 is ambiguous. Both follow-up motions 1763 and 1764 match 3A83 and 3A84. Corner commands 128 and 129 match 195B and 195C against 3D2A and 3D2B. The ROM test checks both performers in both cases.
- 25 commands use a native rule with a different motion. The importer now supplies the selected Revenge motion on these routes. Five generated reversal commands bring the total to 30 routes. The 18 distinct actions use 16 pairs and two solo tracks. The `equivalent` flag in `revenge_moves.h` describes the host motion before resolution.
- Running grabs have a separate acquisition animation. On 104 and 105, keep the native approach, miss and opposite-facing branch. When 80129FE0 requests offset 1, use 1C19 and 1C1A for the front Cutter or 1C25 and 1C26 for the rear grab. The running Cutter omits ten ticks of setup and lands on tick 30. Its sound record is empty. Recover the cues from the standing action and shift the ones after setup. The rear pair matches 159C and 159D. The rear turnbuckle uses the falling neckbreaker and the corresponding corner reversal. The hanging stretch hands off to the original submission loop.
- `cutter.h` checks the donor fields and lengths before publishing any action. The two roles occupy consecutive private file numbers. Each motion owns a separate event row in the expansion area, skipping the controller texture at 7D0100. Exit states, sound numbers, release and recovery are translated for Rev 1. These timings need playtesting, especially the rear corner counter and rope breaks.
- Of 157 editable commands, another one uses the generic walk and 27 keep their defaults. Eighteen were empty on the test profile. The nine populated ones were 96, 168, 181, 244, 246, 248, 250, 253 and 255. Four of these (248, 250, 253 and 255) allow only one host choice. Audit the remaining tag, counter and grounded or mode-specific contexts before the next roster batch. An empty or unverified donor entry is insufficient evidence for a move replacement.
- No Mercy supplies damage, spirit, collision, pins, submission and reversal rules. The Revenge parameter and damage records are retained for future conversion. The template still supplies abilities, AI preferences, size and stance.

## How the bridge works

1. The registry verifies the player's canonical USA Revenge image. [revenge_files.h](https://github.com/Destorino5/WWFNoMercyRecompLinux/blob/experimental/aki-megamix/linux/megamix/revenge_files.h) bounds each one-based file ID against the next offset in the table at `0xCE2752`. The low address bit selects AKI compression. Data offsets are relative to `0xDAC50`.
2. [revenge.cpp](https://github.com/Destorino5/WWFNoMercyRecompLinux/blob/experimental/aki-megamix/linux/megamix/revenge.cpp) follows wrestler `0004` through the body, costume and head tables. It resolves the original palettes, applies the skin ramp, and builds 20 F3DEX2 mesh/material lists per attire from the indexed faces, UVs, joint runs, normals and CI4/CI8 textures. No preconverted game assets are stored in the source tree.
3. A draw hook stages these lists on the current actor's nodes. It binds vertex runs to the appropriate world matrices, including vertices welded to adjacent bones. Lighting uses the game's light position and intensities and follows its CPU vertex calculation at `0x80001B10`. The original node links, counts and pointers are restored immediately after display-list emission. Geometry lives in reserved Expansion Pak pages `0x80760000–0x8079FFFF` and `0x807B0000–0x807BFFFF`. Frame parity separates mutable display lists and vertex colours. The intervening page is reserved for the arena.
4. Files `014F`, `0150` and `0151` contain DDP's 64-byte parameter record, 279 damage records and 763 motion fields. Nonzero motion offsets are relative to `110B`. The donor profile loads 366 distinct motion files, including the two entrance taunts consumed by the entrance controller. A source field can be the partner, a counter or a continuation of another field.
5. At `0x8013CF04` inside USA Rev 1's `0x8013CBAC`, the game has decoded a packed command but has yet to derive its damage, continuations and reversal chain. Only the selected DDP player can return a different master index here. The code checks the active motion-offset table (`01F0`) and the parallel damage-index table (`01F1`). Invalid bindings retain the engine's decoded value. The engine expands the remaining records itself. The final audit at `0x8013D5FC` reads the actual command indices at `0x8008FA70 + 0x448 * player`.
6. [revenge_patch.py](https://github.com/Destorino5/WWFNoMercyRecompLinux/blob/experimental/aki-megamix/linux/megamix/revenge_patch.py) checks the exact generated-C insertion sites and patches staging copies. A version mismatch stops patching. The original generated units remain intact under the standard integration script.

## The front Diamond Cutter

Commands 70 and 72 keep the stock 0884 rule when the game prepares the combat record. For DDP only, after the command resolves at 800EC71C, the live action becomes 6E10. The move reader at 80130878 returns 6E10 or 6E11 according to role. The defender can be an ordinary roster member. The expanded number never enters the cartridge master table.

Revenge moveset fields 116 and 117 point to 156E and 156F. The attacker has 57 keys over 112 ticks. The defender has 33 over 64. File 020F supplies the event times. Translate the three attack sounds and the mat impact at tick 40, then hand off to the Rev 1 standing and prone states. Test 5 keeps the host damage, spirit, counters and pin eligibility. A reversal or continuation needs its own validation before reusing this pattern for another move.

The standalone test exercises both commands, both actor tracks, other player slots, all pose keys and an unrelated command. In an instrumented CPU match, forcing command 70 on the first front grapple produced a replay and recovery against The Rock. Against Kane, both tracks reached tick 40 together. The release has no forced input. Check ordinary special activation and reversals manually.

## Championship close-ups

The host can cull a joint whose matrix another visible mesh still needs. At `0x8000266C` the importer packs that joint’s current matrix for this task without adding an invisible mesh to the draw list. In a story close-up, the original depth sort can put the face behind the chest. When the sorted list contains both parts in the same group, the importer submits the chest before the face. Each list keeps its own transforms. Original node links are restored after the draw.

## Rig compatibility and seams

The USA Revenge and No Mercy USA Rev 1 joint solvers share an identical 80-byte layout at cartridge offsets `0x313C0` and `0x48AD0`. It contains 20 signed XY pivot pairs (root plus 19 joints), 20 solve-order indices and 20 parent indices. The two-cartridge test compares every byte. DDP can use the host pose directly, including the extra poses in Smooth mode. This comparison does not establish compatibility with other games or body-specific scaling.

Mesh IDs and joint IDs differ. The original 19 vertices of Bulldog’s neck mesh 4 use chest joint 3 and head joint 5. Test 12.6 adds eight chest-bound copies around the shoulder opening, with matching normals and a skin sample from the neck atlas. Six triangles close the opening before the outside strip draws. Back-face culling hides the underside of the throat. Hair mesh 20 belongs to head joint 5. The face draw now submits all three meshes, so it has no dependency on the template drawing a separate neck or hair node. The original hairline, collar and UVs remain in place. The two shirt meshes also share eight border positions. The importer averages the normals once per position across the two pages. Both sides then use the same joint and light direction. The belt, skin, and clothing keep their distinct materials.

The Type 2 diamond print crosses two 128×32 CI4 pages. The lower page begins at upper row 22. In addition to the front UV offsets, the two encodings differ in their shared strip and palette. In 4.5 the importer copies the ten overlapping rows and the 16 chest colours into the lower material. Both pages use the chest coordinates across the front. The rear keeps the two U coordinates at the wrap and aligns the shared T. The rig test decodes the material commands and checks the strip, palette, joint, normals and UVs on both draw parities.

Test 4.6 submits the two shirt sections in one chest draw during the entrance. Their common edge can still open if two independent draws receive different intermediate transforms. The ROM tests inspect both draw parities. Test 5 also weights the shared edge between the two animated torso transforms. It updates every material duplicate of each shared vertex together. A printed line or a lighting break can remain visible even with matching coordinates. The Test 5 playtest confirmed the repair. Keep the peak of the pose in all four attires as a regression check.

Revenge entrance badges also come from the local image. The WCW badge uses file `0x118`. The Hollywood and Wolfpac marks use the central shirt artwork in `0x5F4` and `0x5F6` with their preceding palettes. Set the affiliation in the catalogue for each future import. An assigned video takes priority.

For another donor, compare the pivot, hierarchy, solve order and attachment runs before reusing the host rig. If they differ, preserve the donor bind pose and map each driven joint to a host pose with a bind-space correction. Keep render attachments separate from the joints used for hit detection. Verify both sides of paired grapples before extending that mapping to new moves.

## Verification

Run from the repository root with canonical big-endian images. The standalone test reads both cartridges locally. It uses a test registry and writes no converted files.

```sh
c++ -std=c++20 -O2 -Ilinux linux/megamix/revenge.cpp linux/megamix/revenge_test.cpp -o /tmp/ddp-check
/tmp/ddp-check "/path/to/Revenge-USA.z64" "/path/to/No-Mercy-USA-Rev-1.z64"
```

The first error message is intentional. A truncated image must fail to load. The test checks command-category membership against the target ROM, compares lead pose streams, checks the other player and a deliberately corrupted table, and exercises draw restoration, parity and arena boundaries with synthetic actor nodes. It decodes the generated vertex loads for all 567 vertices in each active slot. It also verifies matrix ownership at six mesh boundaries, including a fixture with no stock hair node, and compares the lighting across the shirt seam.

### Playtest

- Start the Nitro exhibition. Check the audit line once the match has loaded. Verify DDP's hair, face, tattoo, shirt or waistband and trousers in entrance and match cameras.
- At the side-on entrance shot, check for background showing through between the hairline and collar. In the ring, turn away from the camera and perform a taunt and a grapple. Look across the middle of the shirt for gaps or a moving strip of brighter lighting.
- Compare a full entrance with a skipped one. Check both names and verify the second actor never inherits DDP's mesh.
- Test a weak punch, scoop slam, snap suplex, DDT, Manhattan drop, piledriver and aerial clothesline. Try reversing them, pinning and getting up.
- Try the front finisher, special corner grapple, special Irish whip, running grapple and head grapple on a supine opponent. Look for the three cutter variants, a neckbreaker and mounted punches. Report any Rock Bottom, People's Elbow or Rock-specific taunt.
- Test apron transitions, Irish whip, submissions, escapes and victory. Compare 30 and 60 Smooth with interpolation off and 2X. Check for separated joints or a bright silhouette with RT both off and on.
- Return to a stock match and use The Rock. Verify his moves, appearance and taunts are unchanged. Check CAW storage and ordinary save data.

Community reference for file names and AKI data structures is [AKI-Club/VPWStudio](https://github.com/AKI-Club/VPWStudio). The binding tests use the local cartridges as the source of truth.

## Test 12.5 compatibility notes

The solo stage motion for La Parka reads NW2E 1D28 without changing the arm keys. The chair walk reads Rev 1 306D. The black bat for Sting Types 2 and 4 uses NW2E models 0401 and 0404 with palette 0402 and texture 0403. Only the qualifying bat instance gets that display list. The normal weapon code handles ownership. British Bulldog’s 0B11 neck strip restores back-face culling after its two-sided draw.

Special commands 230 and 235 read fields 353 and 358. Check both across all 63 records with the two-cartridge test. When the rear-corner heavy pair is 1971/1972, as on Konnan, keep the entire 130–139 sequence on native rules. The command reader test includes the generated counter commands between the editable ones.

### Optional local WCW artwork

The broadcast samples and game captures are private inputs. To recreate the pack, compile the converter from the repository root with the RT64 submodule available. Pass the directory containing the six original PNGs as the working directory, including the original filenames and sizes listed in the tool. The stage directory needs six clean, empty in-game frames at 512 × 384 named `nitro.jpg`, `havoc.jpg`, `souled-out.jpg`, `bash-at-the-beach.jpg`, `starrcade.jpg` and `superbrawl.jpg`.

```sh
root="$PWD"
c++ -O2 -std=c++20 linux/megamix/tools/plates.cpp -o "$root/pack-plates"
out="$root/assets/megamix/broadcast"
mkdir -p "$out"
(cd "$sample_directory" && "$root/pack-plates" "$out" "$stage_directory")
```

Set both directory variables to absolute paths first. For a separate installation, copy the resulting `broadcast` directory into its `assets/megamix` directory. Each plate contains four indexed 64 × 64 textures. The VS screen reads a shared palette and forty indexed 64 × 30 tiles. Run the venue cartridge test once with the output present and once without it to check the original fallback. Do not commit local images, converted artwork or ROM data.
