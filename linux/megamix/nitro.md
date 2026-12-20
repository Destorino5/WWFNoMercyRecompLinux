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
local video and audio setup. The stage displays the donor logo without a clip.

## Venue ownership

The exhibition registry gives Nitro venue ID `0x564e0001`. The executable
routes it through the existing RAW match layout. This keeps the collision,
ring rules, cameras and entrance path usable without indexing fixed-size
ROM tables with a new value. The standard arena picker and save format stay
unchanged. The exhibition selector is currently the way to select Nitro.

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
| `80003050` | Update the portal immediately before handing off the scene. |
| `80108038` | At the event-logo draw only, use a private AKI TEX at `807A1000–807A182F`. The native nameplate cache and layout stay intact. |

## Import and adaptation

`registry.cpp` normalizes and verifies the full donor before `initNitro`.
`revenge_files.h` decodes each required entry. `nitro.cpp` checks the
NTSC-U venue definition at cartridge offsets `374B6` and `374F2` and
loads its ten model/material pairs in original order. These offsets and the
following IDs are hexadecimal. No extracted assets ship with the code.

| Revenge source | Use in Nitro |
| --- | --- |
| `360–368`, `314` | Centre logo panel, twin towers, lights, banners, WCW signs and lit floor. |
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

The close-up entrance and the match each load a separate stage. The close-up
fits the donor geometry to a wider local opening and a 73-object list. The
arena version follows the guest's rising aisle and meets the deck at world
`z=2310`, `y=160`. The portal towers are at `z=2490`. Both use the same
private panel key. The host keeps the full-colour 640×360 frame. For
the game's native display list it also generates a 64×36 reference,
quantized to 15 colours plus opaque black and letterboxed on the 64×64
panel. This keeps the screen inside its original 2 KiB texture budget and
lets the wrestler occlude it. The code checks both guest cache entries and
their reference counts before uploading, then restores the logo when the
clip ends. Stationary signs use an independent key.

The Vulkan upload worker compares all 2048 bytes and the active palette
against a bounded queue of eight reference images. An exact match uploads
the original 640×360 movie into a 640×640 surface with the same black bars
and UV coordinates. This uses the actual in-world geometry, including depth,
and works independently of HUD density. Ending playback or releasing the
panel clears the queue. A missing match uses the low-resolution reference.
Set `NM_NITRO_LOG=1` to check for `Nitro FMV` uploads.

## Limits and tests

This is a fitted presentation of Nitro. Revenge's original floor was flat.
The walkable slope, upper bowl, scaffolding, collision shapes, interactive
objects such as the steps, and camera system still use No Mercy geometry.
Spectators repeat more often because the donor has fewer variants. The fallback panel has N64
resolution and visible colour banding, especially in gradients. Additional venues and stock match types need their own checks.

To exercise the importer without starting the game, run these commands from
`linux/megamix` with the canonical donor saved in the profile.

```sh
c++ -std=c++20 -Wall -Wextra -Werror -O2 nitro.cpp nitro_test.cpp -o /tmp/nitro-test
/tmp/nitro-test "/path/to/profile/megamix/wcw.revenge.us.z64"
```

The fixture checks malformed input, inactive-card isolation, mesh identity,
both stage tables, the event logo, dynamic rope colours, letterboxing, image
restoration and refusal to write into a released panel.

For playtesting, check the following.

- Launch Nitro with and without a DDP clip. Watch the wide shot, stage pose,
  aisle walk and ring pose. The video belongs on the portal and should never
  cover the frame. The entrance plate should show the Nitro emblem.
- Skip each entrance at a different point. Check that no video, stage or RAW
  logo remains behind the ring once the match starts.
- Check all four aprons, corners, rope rebounds, steps and ringside movement.
  Look for gaps where the floor meets a rail or a player's feet.
- Compare RT off with Steady at 60 and 120 presentations per second. Check
  the crowd, sign edges, floor shadows and panel when the camera cuts.
- Restart with `--megamix raw` using the same profile. Confirm normal RAW
  stage, audience, red ropes and nameplate. Also start a regular match.
- For diagnostics, set `NM_NITRO_LOG=1` to log requested arrays, virtual
  files, panel playback and restoration.
