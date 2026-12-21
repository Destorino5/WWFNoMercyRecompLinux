# Test 7.1 · Halloween Havoc and the WCW walkouts

Extract the complete archive into a fresh folder. Keep the existing profile, cartridge imports and media. Choose **AKI Megamix**, press the mapped **L** once from **SUPERSTARS 1** for **WCW 1998 1**, then choose **WCW** on Arena. The [first page guide](megamix-test-7.md) lists the roster and move comparisons.

## Quick playtest

1. **Arena selection.** Scroll from WCW Nitro to Halloween Havoc and back. Compare white lettering, baseline, spacing and highlights. The preview and VS badge still use the event artwork.
2. **Goldberg vs Booker T at Havoc.** Try 60 Smooth with interpolation off. Watch their leading boot as they leave the right side of the mask. They should turn towards the aisle, clear the end of the railing and continue forward. Check the same turn from the opposite side with a manager.
3. **Goldberg.** Look for the original spark curtain, breath and first burst, then two more fans of sparks on the last arm movements. Listen for one sound per burst. Skip during one of the final fans and check the next entrance for stray sparks or sound.
4. **Booker T.** Watch for four columns of fire on the original arm raise. The wide shot and the flames last two more seconds. He should finish the upper-body motion and walk to the ring. Check the bases of the flames with Steady RT and the frame timing with 2× interpolation.
5. **Ring.** Check the skull and lettering between the ropes, especially during a pin, a ringside camera cut and a trip to the stage and back. Look for a seam around the square, missing patches or flicker with RT on. The corner logos should have dark padded backing even when viewed against the bright mat.
6. **WCW Benoit vs WCW Jericho.** Both walk. Listen for a cheer on Benoit's in-ring taunt and boos and whistles on Jericho's. Swap player order and compare the 1998 and 2000 Jerichos in one match. Check an early skip, local music and the fallback score.
7. **DDP and the other imports.** Check DDP's deliberate sprint after BANG and a normal walking entrance on RAW and Nitro. A Rumble run-in still follows the game's run-in rules. Finish with a Nitro rematch to check the mat, corner pads and menu art change back.

## What changed

The WCW list uses the same 128×32 No Mercy texture format and white letter shapes as Nitro. The ring has its original 64×64 Revenge print at the same physical size. The old combined mat gave it just 26×26 pixels. Eight surrounding sections meet the print edge to edge. The centre uses a free part of the apron draw list so there is no second surface underneath it. The stage sign retains its transparent edges. Only the turnbuckle material gets an opaque backing.

Havoc's bend now uses distance along the curve for the solo approach. Both the solo and stock entrance paths account for the reflected horizontal axis. The path joins the centreline 68 game units before the barrier starts. Walking is the default for new imports. DDP's sprint is the explicit exception. The in-ring reactions use the local crowd channel and the event timings of the matching No Mercy motions. WCW Jericho has his own reaction. The original WWF editions retain their stock audio.

Booker's extra 60 game ticks sit at the high point of the 62-tick gesture. The camera, flames and light continue on the entrance clock, then he lowers his arms using the rest of the motion. Goldberg's additional bursts use the spent curtain particles. The effect and the ray-traced lighting share their firing times and tube positions.

## Scope

The eight new photo portraits are deferred to the next build by agreement. The existing previews remain until the WCW-era photos are supplied. DDP's portrait is unchanged. No new roster IDs, move assignments, save migrations or controller settings are needed.

Development checks used both cartridges, software Vulkan, the game's audio output and the automated entrance, venue, roster, motion and renderer tests. Check Steady RT, 120 Hz output and the final look at 1440p on the actual GPU.
