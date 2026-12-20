# Monday Nitro on Linux

Start the exhibition with your own WCW/nWo Revenge USA cartridge image and a
configured No Mercy USA Rev 1 profile.

```sh
./NoMercyRecompiled --revenge "/path/to/WCW-nWo Revenge (USA).zip" --megamix nitro
```

Subsequent launches can use `--megamix nitro` alone. To isolate the venue from
the DDP import, use `--megamix kane,tazz,nitro`. For the regular selector, choose **AKI Megamix** in the launcher. The donor is stored locally at `megamix/wcw.revenge.us.z64` under
the profile reported by `--config-dir`. See [media.md](media.md) for optional
theme audio. Nitro has a static sign above the opening. Even if a local
movie is present, no entrance video should appear in this venue.

## Venue ownership

Use C-left or C-right in Arena to switch between WWF and WCW. Test 4.5 shows one Monday Nitro in the same list with the native preview and cursor. Nitro retains host ID `0x564e0001` and PPV ID `0x0B`. Existing PPV events from Test 4.4 using `0x0B–0x1E` all load Nitro. The opening pan on screen `0x28` activates the chosen venue before the VS screen.

The build runs `nitro_patch.py` on temporary copies of generated functions.
The script checks its target addresses, accepts an identical second run and
rejects missing, duplicate or partially patched functions. The importer never
writes either cartridge or replaces stock file table entries. The menu can resolve the original label, six preview tiles and the twenty numbered labels, brands and scrollbar at `0x7120–0x7137` before a Nitro card is active. The other private files in `0x7000–0x70ff` belong to the active venue.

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
| `03E`, `03F` | 58 mesh and triangle blocks, nine material pairs and the native event emblem. The close-up stage and the playable stage share the same set. |
| `360–368`, `314` | Distant set. Centre sign, twin towers, lights, banners, WCW letters and lit floor. |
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

The room loader requests 73 stage objects. Archive `03E` supplies 29
meshes. Both WCW letter fronts reset the 32-vertex cache near the end,
so the importer builds 31 batches. It checks member offsets, texture
sizes, indices and signed coordinate ranges before publishing the files.
The importer fits the original 3,000-unit floor to a 900-unit deck,
keeps the four trusses in depth and rotates each WCW plinth with its
letters to meet the No Mercy wall at `z=-120`. This keeps the side lanes
clear without replacing collision segments `12E` and `134`. The donor's
tower lights use the same material as the distant set.

The close-up walkout reads the arena’s own No Mercy rail mesh `581` from the local cartridge. Its arena origin is 1500, so the close-up uses 1500 − 2300 = −800 in addition to its authored origin. Only that origin changes. File `70DD` uses the same Revenge rail material as the arena. This retains both sides of the aisle during the pose and run. Fight room 10 leaves this slot empty to keep the playable return route clear.

The walkout uses a flat approach. In fight room 10 the loader substitutes
a level floor down to `z=-540` and the sloping return surface that drops
200 units by `z=-1040`. The transition, collision, hit detection, AI and
fight camera remain game-owned. The stage still loads separately from
ringside. The ring view uses the lower-detail set at `z=2490`. The walk
controller translates the runner's depth by 2,300 units at the cut.

The event graphic at member 18 of archive `03F` is a 64×64 TEX image.
The entrance nameplate and the native VS group use that graphic. The
arena sign stays static. DDP's Nitro entrance takes the neutral light
preset and native fades. No entrant gets a full-screen or stage video here.

The original level floor from mesh `314` now meets the end of the guardrails
at `z=2020`. Two additional tiles span the aisle to the ringside mats at
`z=530`. The middle tile reverses the texture coordinates to keep the joins
continuous. The central path meets the rails at `x=±150`, with darker floor
sections under the flanking signs. The floor, towers and wrestler's walking
path all start at `y=0`. The ring slide still supplies the rise onto the mat.
The five original stage effect origins at `z=2350` in rows `80131DAC–80131DCC`
also follow the floor. The loader substitutes `y=0` only as it reads the
original height of 160, leaving the source rows and effects untouched.
The match uses the distant set from ringside until the game enters the stage room.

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
triangle bounds, tower positions, plinth clearance and the playable return slope. It checks the original logo bytes, retired movie IDs, event emblem
and dynamic rope colours. The lighting check covers both players and an inactive card. Supply the No Mercy USA Rev 1 .z64 as a second argument to check menu artwork too.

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
