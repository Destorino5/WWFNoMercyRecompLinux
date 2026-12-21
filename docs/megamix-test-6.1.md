# AKI Megamix Test 6.1

Extract the full archive to a fresh directory and use your existing profile. Choose **AKI Megamix**. This update adds the red opening flare for Buh Buh Ray and D-Von. The Rock's brief rope contact issue stays on the polish list. The [Revenge import plan](aki-megamix-roadmap.md#revenge-import-plan) is a proposal for later tests.

## What to watch

1. **Buh Buh Ray on RAW.** Start at 60 Smooth, interpolation off, RT off. Look towards the upper right in the wide shot. A single red charge should cross the frame and reach the centre of the raised stage on the first bang, about three seconds into the opener. The side and aisle effects should follow as before.
2. **D-Von on Nitro.** Reverse the entrants. Look for contact with the flat floor at the doorway, with no gap above it. Check that the second brother gets his own shot. Repeat on SmackDown and on a small flat set through the normal venue selector.
3. **Light and timing.** Try Steady RT and then 2× interpolation. Check for red light on surfaces near the moving flare and the transition to the usual blast. Listen for the original three volleys without a second ignition sound. Verify the music and walkout stay in time.
4. **Skip and rematch.** Skip during the descent. The next entrance should start cleanly. Try Paul Bearer (Earl Hebner Type 3) or ORIGINAL3. Their shared three groups should still play on their own. Keep an eye on your custom music and video assignments.

For a direct repeat with both games already installed, run one line at a time from the extracted directory.

```sh
./NoMercyRecompiled --megamix buh-buh-ray-dudley,d-von-dudley,raw
./NoMercyRecompiled --megamix d-von-dudley,buh-buh-ray-dudley,nitro
```

The [Test 6 checklist](megamix-test-6.md) covers the other presets. The opening shots were checked with software Vulkan on RAW and Nitro. Real GPU lighting, other camera angles and high-refresh playback still need a playtest.
