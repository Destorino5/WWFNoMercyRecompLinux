# AKI Megamix Test 4.3.2

This build addresses the World Wrestling Federation Championship freeze in Chapter 2, **Rebellion**. Extract the complete archive into a new folder and launch **NoMercyRecompiled**. Choose **AKI Megamix** and keep your existing profile, saves, entrances and game imports. An existing Chapter 2 save is enough to test the fix.

## Retest

Start with **60 (Smooth)**, **Interpolation Off**, **RT Off** and entrances enabled.

1. **Continue a saved chapter.** Load the heavyweight title story with DDP. Let his entrance play. The white flash should clear into the in-ring dialogue with DDP holding the microphone.
2. **Check the cast.** Watch Triple H and X-Pac, then The Rock. The Rock should appear as himself and join DDP for the tag match. Play through a tag and check both partners.
3. **Skip the entrance.** On another run, skip DDP's entrance during his stage pose. Expect the same dialogue and match. Check once with your usual RT settings.
4. **Check the results screen** if you replay Chapter 1. Select an identifiable DDP outfit and lose to Taka by count-out. Check DDP's face, outfit and name together, then continue straight into Rebellion.

The [4.3.1 Rumble and Nitro checks](megamix-test-4.3.1.md) passed in player testing. You can leave them out of this retest.

## If the frame rate stays near 20

F9 counts successful Vulkan presents. The Game and Poses figures count separate stages of the game loop. A frozen frame keeps the last numbers on screen. The recording also shows 20 FPS during active play before the freeze. That sustained slowdown is still under investigation.

From a terminal in the extracted game folder, run the following command. Choose **AKI Megamix** as usual.

```sh
WCW_HFR_LOG=1 ./NoMercyRecompiled 2>&1 | grep --line-buffered '^\[timing\]' > "$HOME/no-mercy-fps.log"
```

Keep the same graphics settings. Spend about ten seconds in Exhibition and ten seconds in Championship, then quit. Share the timing log from your home folder and say where the slowdown started. The command filters out unrelated output and local media paths. Launch normally to turn logging off.

The log shows display size, reported refresh rate, source and target rates, successful presents per second and the count of skipped or held frames. Each timing measures elapsed time on the presentation thread in milliseconds per completed frame. The figures cover waiting for work, window checks, workload completion, pacing, image acquisition, command recording, the graphics fence, swapchain waits and presentation. They exclude some processing between those steps. No extra GPU queries or waits are issued.

## What changed

The story reuses an actor from the entrance when it cuts to dialogue. Seeking back into DDP's pose sent a Revenge animation number to No Mercy's cartridge reader, which waited indefinitely. The [motion reader](../linux/megamix/walk.md#championship-handoff) now supplies that keyframe directly. The story can then assign the next role normally. Loading a saved chapter also resolves its own entrance cast. The results screen uses its committed wrestler and outfit.

The original freeze was reproduced with RT off. Linux software Vulkan tests covered a Chapter 1 count-out, the results screen, a direct continuation, and reloading a Chapter 2 save with and without entrance input. The tag match started and DDP loaded all 111 previously converted actions. These checks cover this route through Rebellion. Other Championship branches and NVIDIA display timing still need separate verification.
