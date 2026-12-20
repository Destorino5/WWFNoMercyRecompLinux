# AKI Megamix Test 4.3

The quickest way to check this build is to put DDP opposite The Rock on Nitro, then book a tag match with DDP in all four attires. The first match checks the preview and the entrance. The second checks that each player keeps an independent outfit through the matchup screen and into the ring.

## Start here

1. Extract the entire archive into a fresh folder. Keep your existing profile, entrance media and ROM imports. Launch **NoMercyRecompiled** and choose **AKI Megamix**. This replaces the **Megamix Exhibition** label. The command line still accepts `./NoMercyRecompiled --megamix exhibition`.
2. Use your No Mercy USA Rev 1 and WCW/nWo Revenge USA images. Megamix uses the separate `saves/aki-megamix/` directory in your profile. **Start Game** opens the normal save. Run `./NoMercyRecompiled --config-dir` to locate the profile.
3. Start at **60 (Smooth)** with **Interpolation Off** and **RT Off**. Turn entrances on. In Arena, Up from RAW wraps to **WCW NITRO**. On Superstar Select, N64 L from **SUPERSTARS 1** reaches **WCW 1998 1**.
4. Leave DDP highlighted for 30–45 seconds. His idle animation should alternate with the diamond pose. Confirm The Rock first, then watch DDP again in the other slot. Cancel, change stables and return. The Rock should keep his own poses and outfits.

## Four Revenge attires

Use the normal Type arrows on DDP. The game should move to an unused Type when the same wrestler is selected again.

| Type | What to look for |
| --- | --- |
| 1 | Shirtless, jeans and a light waistband |
| 2 | Blue diamond shirt from the earlier tests |
| 3 | Shirtless, jeans and a dark waistband |
| 4 | Alternate DDP shirt and dark trousers |

Types 1 and 3 share a body kit in Revenge. The waist colour is the easiest difference to spot. Check all four on the tag matchup screen. Watch the entrances, tag each partner in, finish and rematch. Then replace one DDP with The Rock and check his four original Types.

## Entrance checks

- **DDP** — On Nitro, let him walk forward and raise the diamond. As his hands come down on the BANG, look for three simultaneous white charges behind him, one explosion sound and smoke drifting upwards. Repeat on RAW where the approach is shorter. Check that the effect clears before the aisle and does not repeat on his ring pose.
- **Kane** — Try RAW, Nitro and another arena. Look for the opening fire, red from ignition, four post flames when he drops his arms and a gradual return to normal lighting. Skip a second run just before the fire and watch the next entrant.
- **Tazz** — Check the repeated fountains and the separate big explosion. On Nitro they should sit on the flat stage. Nitro should never play a video. Compare a venue with a video wall against one without.
- **Rendering** — Repeat the hand drop with Steady RT, then with 2X interpolation. Watch for repeated sound, disappearing blasts, flashes on the HUD or persistent light on the next entrant. Note the arena, mode, player slot and selected Type if anything differs.

**Timing note.** Arenas without a video wall may need different timings for Kane and Tazz. This build keeps those stage timings intact. Record any early cut or late ignition for the later entrance pass. The music-synchronised Kane edit remains specific to RAW.

## Mode checklist

Use the selectors each mode normally provides. A scripted arena, opponent or match without entrances should keep its original behaviour. Team entrances keep the game's shared choreography. The individual post and diamond poses require an individual walkout.

| Where | Check |
| --- | --- |
| Exhibition | Single, Tag, Triple Threat, Handicap and Cage. Put DDP in the last available slot, change the arena, cancel and reselect. |
| Ladder, Iron Man and Guest Referee | Check Nitro and both competitor orders. Try DDP as referee as well. Watch the match type, names, partners and referee during the introduction and finish. |
| Royal Rumble | Try a starting slot and a later entrant. Check identity and attire after an elimination and replacement. |
| King of the Ring | Put DDP on the bracket and advance him a round. Confirm Nitro stays selected for matches between other wrestlers. |
| Pay Per View | Set Nitro, return to the card and reopen Arena. Book DDP, check both portraits, then play the event and check the opening arena shot. If you keep a card, check it after reloading. Change the venue back to RAW and check the next event. |
| Survival and Championship | Pick DDP. Check the first opponent and subsequent round. Use Nitro where offered. Championship should still choose its scripted opponents and venues. |
| After play | Return to a stock matchup on RAW, quit and start normally. Check the original save, CAWs, unlocks and absence of Megamix roster pages. |

## What changed and what was checked

- US Rev 1 selects from three preview actions. Test 4.2 handled only E5. E3, E4 and E5 now all resolve to Revenge's diamond pose for DDP. The game still controls the intervals. The four outfits come from the donor's records, meshes and colour selections. See [DDP import](../linux/megamix/revenge.md) for the existing partial move conversion.
- Roster and venue selection use the original controls and lists. Match identity follows the four live competitor records. Pay Per View stores its own arena choice, so it needs a stable venue ID independent of the unlocked row count. See [Nitro](../linux/megamix/nitro.md).
- The new effect has its own ID, `0x50590004`. Frame 74 of the imported stage motion drives all three charges. Raster effects and Vulkan RT lights share their positions. See [entrances](../linux/megamix/walk.md) and [pyro](../linux/megamix/pyro.md).
- Automated Linux playthroughs reached gameplay in singles, tag, Triple Threat, Handicap, Cage, Ladder, Iron Man, Guest Referee, Royal Rumble, King of the Ring, a one-match Pay Per View and the opening World Heavyweight Championship match. The four-DDP tag test loaded all 111 existing bindings for each player. Other checks covered Survival entrances, Pay Per View arena re-entry, card portraits and opening pan, all three preview choices in standalone tests, and the four unlock combinations for the arena list.
- Software Vulkan captures covered DDP on RAW and Nitro, Kane in Survival at No Mercy and Tazz on Nitro. A separate RAW capture used Balanced RT with Steady updates. Sound checks counted cue dispatches with dummy audio. Listening, controller feel, hardware frame pacing, complete events, save/reload and every combination of venue and entrance still need playtesting.

The [roadmap](aki-megamix-roadmap.md) keeps the 50-wrestler and 20-arena capacity test separate in 4.4. This build has one DDP roster entry with four Types and one Nitro venue.
