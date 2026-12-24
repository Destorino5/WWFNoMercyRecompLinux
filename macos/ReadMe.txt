WWF No Mercy Recompiled • AKI Megamix Test 12.6
Apple silicon • macOS 14 or later • Metal
Experimental Apple silicon build 12.6.0

Updating from Test 12.5

Quit the old app and replace it in Applications. Keep your existing profile.
Your saves and video assignments stay in your existing profile.
If both games are already imported, go straight to Start Game or AKI Megamix.

First launch

1. Extract the ZIP in Finder. Move NoMercyRecompiled.app into Applications.
2. Open the app. This personal test build is ad hoc signed. Apple has not
   notarised it. If macOS asks for approval, check the app and use System
   Settings > Privacy & Security > Open Anyway for this app if you trust it.
3. Select Load ROM and choose WWF No Mercy (USA, Rev 1).
4. Select AKI Megamix and choose WCW/nWo Revenge (USA) when prompted.
   Both pickers accept the original ZIP or a single .z64, .v64 or .n64 file.
   The two cartridges are kept in your own profile. The regular Start Game
   button runs No Mercy on its own.

Start with 60 (Smooth), Interpolation Off and Auto resolution. The first
launch may take a moment while Metal compiles its shaders. Once a match
looks right, try 2X interpolation on a 120 Hz display.

This version uses standard lighting and SDR. Ray tracing, HDR output and
the CRT filter are unavailable. The original game audio and entrance reels
work independently of FFmpeg. The Entrances menu accepts local files.
Optional custom media playback needs ffmpeg on PATH or in /opt/homebrew/bin
or /usr/local/bin. The Mac app excludes the link downloader.

Quick checks

• With a clip assigned, reopen Entrances and scroll, click and save again.
• Check the game thumbnail in AltTab before and after launching a match.
• Press A during the WCW matchup and check the stage through the fade.
• Try British Bulldog at Halloween Havoc and turn his back to the camera.
• Check Superstars 6, Ladies and Hidden 1. EWF and DAR remain separate.
• Check the stage, nameplates, entrance effects, HUD and sound.
• Try fullscreen, a controller, and a switch back to windowed mode.
• Quit from the launcher and after a match. Reopen AKI Megamix. Confirm the cartridges and settings persist.

Saves, settings and logs

In Finder press Shift-Command-G and enter
~/Library/Application Support/NoMercyRecompiled/

For a freeze, select NoMercyRecompiled in Activity Monitor and use
Sample Process while it is stuck. Keep a copy of
NoMercyRecompiled.log from that folder before relaunching. A new launch
replaces it. If macOS shows a crash report, keep that as well. Leave the
files inside the app bundle unchanged so its signature stays valid.
