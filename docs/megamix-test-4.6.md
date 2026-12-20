# AKI Megamix Test 4.6

**Leave the camera on the entrance, or press N64 Z to watch the video.** Press Z again to go back. The same entrance and music continue in the background. The viewer closes at the aisle. You can use it at Nitro and Royal Rumble, even though neither venue has a screen.

Extract the whole build to a fresh folder. Run **NoMercyRecompiled** and choose **AKI Megamix**. Keep the previous profile, saves, No Mercy USA Rev 1 and Revenge USA imports. **Start Game** opens the original roster. For DDP, press N64 L once from SUPERSTARS 1 and choose WCW 1998 1. For Nitro, use C-left or C-right in Arena to switch to WCW.

## Entrance media

- **No video assigned** uses the animated images for the wrestler and attire from No Mercy. A music file alone keeps those images. DDP gets the WCW badge from Revenge. The importer can also select the white nWo and red Wolfpac badges by affiliation. DDP is still the only playable Revenge import.
- **An assigned movie** plays on the venue screen. Its soundtrack plays unless you assign separate music. A silent movie keeps the existing music. To test the fallback, clear just the video column, save and start another match. If the cartridge has no reel for that selection, the venue can retain its sign.
- **An optional YouTube import** starts in the launcher. Copy a link you have permission to download, open **Entrances** and click **YouTube** on the right wrestler and edition. Confirm the video ID and choose **Import video** or **Music only**, then **Save & close**. The video choice preserves any separate music override. Cancel stops a pending transfer. Downloads stay in the profile under `megamix/downloads`. Discarding edits leaves the prior mappings intact.
- Local playback needs FFmpeg. Link import also needs Python 3 and yt-dlp available to the game. Keep `media_import.py` next to the executable. Steam may have a different PATH from the terminal. Run `./NoMercyRecompiled --config-dir` to find the profile. More details are in the [media guide](../linux/megamix/media.md).

## Essential playtest

Start at **1440p, 60 (Smooth), Interpolation Off, RT Off**. Try the first three matches again with **Steady RT**, then try one with **2X**. Keep the same media between runs.

| Match or action | What to check |
| --- | --- |
| Triple H with Stephanie vs The Rock on RAW | Look for the bottle pour and spray on stage. Watch the turn to the left apron as seen from the entrance. Stephanie should stay on the floor clapping during the second spray. Check water direction, hands, feet and lighting on both shots. The Rock should approach a corner inside the ring, climb, raise his arm and come down cleanly. |
| Kane vs Tazz on Nitro | The stage stays dark through the camera moves. Fire should hit around 12 seconds. Check the right barrier, steady red light through the walk, four post jets and the fade back to normal. Tazz should follow the big explosion on the music drop. Repeat on RAW to compare timing. |
| DDP vs Kane on RAW and Nitro | Watch the ring pan, stage push and walkout at about eight seconds, then the diamond, three white blasts and run. Check the centre of the chest at full arm extension, front and back, especially Type 2. Try a second outfit. DDP's video should appear on RAW and leave the Nitro set alone. |
| Unassigned, music only, then video | On RAW, compare a stock wrestler's changing images and DDP's WCW logo. Use Z twice, then leave it on through a cut. Try Nitro too. Check the same moment in the music when returning. The next entrant should have their own reel and ordinary camera. |
| Skip and rematch | Skip while in the viewer, in the middle of the spray and during Kane's fade. Check the next wrestler, match controls, normal sound, lighting, bottle and manager. Try a Rumble run-in and the winner music. |
| Launcher | Cancel a link import, check Back, Escape and controller B. Reopen, save a local edit, then relaunch to check the correct edition. |

### Screen placement

Use a single distinctive video with action in the centre. Check the arena-wide and close stage views wherever the camera includes the screen. After the entrance the arena artwork should return.

| Arena | Display |
| --- | --- |
| RAW, No Mercy | Main central panel |
| SmackDown | Right oval, leaving the other signs alone |
| King of the Ring | High panel above the stage logo |
| SummerSlam | Small logo area inside the truss |
| Survivor Series | Centre crop in the animated sign, continuous across both halves |
| WrestleMania | WrestleMania logo area |
| Royal Rumble, Nitro | No physical screen. Z still works during the stage sequence |

## What this test can establish

The cartridge still supplies the actors, animations, entrance order and match handoff. The Rock uses No Mercy's existing corner action. Triple H uses a second section of his bottle motion on the apron. Stephanie follows when paired by the entrance script. Other partners retain their normal group entrances. The water uses timed streams, droplets and mist. The base arena colours work without RT. Two extra moving lights run in the RT pass during the water shots and overhead lights accompany DDP's opening.

The stage and ring still load separately. Keep venue-specific pyro placement and walkout alignment on the [continuous arena roadmap](aki-megamix-roadmap.md#continuous-stage-aisle-and-ring). The shirt change groups DDP's two torso draws during entrances. Treat the seam, Kane's flicker and the right rail as open visual checks until confirmed on hardware.

All 42 populated No Mercy movie scripts decoded, covering 1,115 cues. The other 16 table entries have no script. The Linux checks used software Vulkan, both local cartridges, generated video patterns and an offline substitute for the network downloader. They cannot establish hardware RT quality, live YouTube availability or 1440p performance. If F9 returns to 20 FPS, compare the same scene with OBS open and closed before changing settings. The build keeps the existing frame pacing.
