# Monday Nitro on Linux

Start the exhibition with your own WCW/nWo Revenge USA cartridge image and a
configured No Mercy USA Rev 1 profile.

```sh
./NoMercyRecompiled --revenge "/path/to/WCW-nWo Revenge (USA).zip" --megamix nitro
```

Subsequent launches can use `--megamix nitro` alone. To isolate the venue from
the DDP import, use `--megamix kane,tazz,nitro`. The launcher also has a Nitro
exhibition. The donor is stored locally at `megamix/wcw.revenge.us.z64` under
the profile reported by `--config-dir`. See [media.md](media.md) for optional
theme audio. Nitro has a static sign above the opening. Even if a local
movie is present, no entrance video should appear in this venue.

## Venue ownership

The exhibition registry gives Nitro venue ID `0x564e0001`. The executable
routes it through the existing RAW match layout. This keeps the collision,
ring rules, cameras and entrance path usable without indexing fixed-size
ROM tables with a new value. Use the WCW page on Arena in Megamix Exhibition or the direct shortcut.
The stock arena table and save format stay unchanged.

The build runs `nitro_patch.py` on temporary copies of generated functions.
The script checks its target addresses, accepts an identical second run and
rejects missing, duplicate or partially patched functions. The importer never
writes either cartridge or replaces stock file table entries. The private
file range `0x7000–0x70ff` only resolves on an active Nitro exhibition.

| No Mercy US 1.1 function | Addition |
| --- | --- |
| `80003BD0`, `80003C94` | Serve decoded sizes and payloads for private file IDs. |
| `80010314` | Supply separate mesh and material arrays in guest scratch space `807A0000–807A0FFF`. Retain native list lengths for teardown. |
| `8000C8CC` | Bind imported post, turnbuckle and barrier materials to collision-aligned models. |
| `80021B10` | Apply the NW2E rope intensity strip to the four live side buffers. Ring physics continue to update the same vertices. |
| `80108038` | At the event-logo draw only, use a private AKI TEX at `807A1000–807A182F`. The native nameplate cache and layout stay intact. |
| `80109418` | After the light profile lookup at `80109450`, use neutral lighting for DDP in Nitro. |
| `8011D05C` (entrance overlay) | Lower the stock stage effect origins to the level floor. |

## Import and adaptation

`registry.cpp` normalizes and verifies the full donor before `initNitro`.
`revenge_files.h` decodes each required entry. `nitro.cpp` checks the
NTSC-U venue definition at cartridge offsets `374B6` and `374F2` and
loads its ten model/material pairs in original order. These offsets and the
following IDs are hexadecimal. No extracted assets ship with the code.

| Revenge source | Use in Nitro |
| --- | --- |
| `360–368`, `314` | Centre sign, twin towers, lights, banners, WCW letters and lit floor. |
| `315–316`, `36B–376` | CI4 stage textures and RGBA5551 palettes. |
| `2F5–2F6`, `2F8–2FB`, `369–36A`, `377–37A` | Outside mats, ring canvas and four full-width apron panels. The four rotations of the outside floor are baked into two native objects. |
| `2EE–2EF`, `2F1–2F2`, `30B–30C` | Posts, turnbuckle links and guardrail surfaces. The pad logo comes from the centre panel of the apron. |
| `325–334` | Alternating Revenge crowd artwork on No Mercy's lower spectator tiers. |
| ROM `37924–37927` | Four monochrome rope vertex values, read by the Revenge code at `8000FC3C`. |

The mesh decoder checks vertex counts and triangle indices, removes
Revenge's texture-dimension byte from the No Mercy UV-offset field and
converts the two games' different vertex brightness conventions. Texture
dimensions and byte counts are checked before creating private file entries.
The donor's spare zero-face model `2F4` fills unused guest object positions.
The ROM file labels in [VPW Studio](https://github.com/AKI-Club/VPWStudio)
helped identify the original venue assets.

## Stage, aisle and entrance camera

The local stage and the arena load different object lists. Both now use the
donor's tower spacing and square sign at their original proportions. Mesh
`360` references the same static palette and texture (`36B`, `36C`) in both
lists. Nitro has no frame upload hook or video surface. The entrance skips
the stock full-screen clip for every wrestler in this venue.

DDP's temporary No Mercy slot supplied a pulsing blue wash. Only the lighting
lookup for his Nitro entrance clears the colour selector (`0x0F00`), using
the native neutral preset and fades. The wrestler record, music and effect
selection remain unchanged. Other entrants retain their own lighting.

The scene loader at `8001D974` places the arena stage at `z=1500`. The mesh
decoder at `8000C1A8` adds 16 times the signed origin byte to the signed
coordinate of each vertex, then multiplies by 10 for these models. Moving
the stage decorations 280 units towards the ring puts the tower bases at
`z=2490`. The local stage uses the same geometry shifted by five origin
steps, with the towers at `z=190`. A point on the close-up stage therefore
translates to arena space by adding 2300 to its depth.

The original level floor from mesh `314` now meets the end of the guardrails
at `z=2020`. Two additional tiles span the aisle to the ringside mats at
`z=530`. The middle tile reverses the texture coordinates to keep the joins
continuous. The central path meets the rails at `x=±150`, with darker floor
sections under the flanking signs. The floor, towers and wrestler's walking
path all start at `y=0`. The ring slide still supplies the rise onto the mat.
The five original stage effect origins at `z=2350` in rows `80131DAC–80131DCC`
also follow the floor. The loader substitutes `y=0` only as it reads the
original height of 160, leaving the source rows and effects untouched.
The match keeps the flat backdrop. No backstage collision or room-transition
code changes.

The [walk controller](walk.md) starts Nitro on a higher ring-centred camera
path. This keeps the close steps and commentary table away from the edge of
the opening sweep where they popped into view. The objects themselves remain
available for the match.

## Limits and tests

This is a fitted version of Nitro. The upper bowl, overhead rigging, collision
shapes and interactive objects still use No Mercy geometry. Spectators repeat
more often because the donor has fewer variants. Backstage transitions and
other match types need separate playtesting.

To exercise the importer without starting the game, run these commands from
`linux/megamix` with the canonical donor saved in the profile.

```sh
c++ -std=c++20 -Wall -Wextra -Werror -O2 nitro.cpp nitro_test.cpp -o /tmp/nitro-test
/tmp/nitro-test "/path/to/profile/megamix/wcw.revenge.us.z64"
```

The fixture checks malformed input, inactive-card isolation, mesh identity,
triangle bounds, level floor joins and tower positions in both coordinate
systems. It checks the original logo bytes, retired movie IDs, event emblem
and dynamic rope colours. The lighting check covers both players and an inactive card.

For playtesting, check the following.

- Run DDP and Kane in Nitro with local movies installed. Watch the first
  ring shot during the fade-in. Check the stairs and commentary desk for
  missing parts or abrupt appearance.
- Check the static Nitro sign above the opening, both WCW side signs and the
  entrance plate. Neither wrestler should get an on-stage or full-screen
  video. Listen for the music through the transition.
- Follow the feet from the stage to the apron. Look for a rise, a floating
  shadow, a missing strip of floor or a jump when the camera cuts.
- Skip each entrance at a different point. Check all four aprons, corners,
  rope rebounds, steps and ringside movement. Walk up the aisle and test a
  backstage transition and return if the match rules allow it.
- Compare RT off with Steady at 60 and 120 presentations per second. Check
  the crowd, sign edges and floor shadows on camera cuts.
- Restart with `--megamix raw` using the same profile. Confirm the RAW stage,
  Titantron, crowd, red ropes and nameplate. Also start a regular match.
- Set `NM_NITRO_LOG=1` to log requested arrays, material IDs and virtual files.
