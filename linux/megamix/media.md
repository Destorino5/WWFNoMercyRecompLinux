# Megamix entrance media

The game reads optional local files. Playback is offline. Only an explicit link import requests a download. Use **Entrances** in the launcher to make changes before starting the game. Playback requires the `ffmpeg` command in the game's PATH. If a clip or decoder is unavailable, the game keeps its own entrance for that stream.

## Shared nWo entrances

Assign a track once in **nWo White** for Hollywood or **nWo Red** for Wolfpac. Each wrestler can still have a personal video and a personal music override. The group membership comes from the Revenge roster page and stays the same across Types. The game checks the personal music override first, then the group track or the group video’s audio. Without one of those, a personal video can supply its own audio. An assigned group movie also fills empty video slots. A personal video takes precedence on the screen.

The launcher shows the inherited group in an empty field. Clearing an individual override restores inheritance. Group paths live in their own entries in the profile, so changing a default requires no edits to the individual rows.

## Launcher library

**Copy to profile** is opt-in. **Save & close** applies it to existing and new assignments in a background task. External sources go under `megamix/media/library/` in separate directories with the original filenames. The same canonical source is copied once per save. Files already inside the profile stay there. Turning the setting off leaves existing copies in place. **Shared** shows other assignments for the same path on hover.

The launcher syncs completed copies before replacing `entrances.json`. Cancelling or failing before replacement removes only the new copies. A missing file keeps its old path and a visible warning. Back up the full `megamix` directory and verify playback before removing any originals.

Back, Escape and controller B leave the library. With unsaved edits the first press asks for confirmation. Save & close keeps the edits. Discard or a second cancel drops them. Leaving during a scan cancels it. An old result cannot apply suggestions to a later visit.

Choose **Scan folder** to preview local assignments. Matching uses whole names, aliases, common spelling errors and era tags. The scanner accepts mixed-case extensions and searches up to 12 nested folders. It does not follow directory symlinks. The scan looks for nonempty regular files with supported extensions. FFmpeg checks the actual streams during playback. A folder scan skips existing assignments. **Review** handles competing tracks and unclear identities.

Use the video and music columns independently. Select a cell to browse, use the cross to clear, then choose **Save & close**. The versioned profile file `megamix/entrances.json` stores absolute paths under independent edition keys such as `wwf-2000/chris-jericho` and `wcw-1998/jericho`. An explicitly cleared assignment suppresses a legacy filename for that row. Saving replaces the settings file atomically. A corrupt or unknown version disables saving to protect the original.

The automatic name table uses `catalogue.h` for each original ID and attire mask. The same lookup selects the playback key at entrance time. The two Jericho entries have distinct playable IDs. Kanyon and Mortis share a slot and use separate keys selected by Type. The Rock is `wwf-2000/rock`. The default music is his in-game theme until a local track is supplied.

## Stage and viewer

On a stage with a screen, a local movie plays automatically on the set. Press N64 **Z** from the opening through the end of the stage pose to watch it full screen. Press Z again to return. The walk to the ring closes the viewer. Nitro and Royal Rumble have no physical screen, but Z still works.

Without a video, the entrance reads the selected wrestler and attire’s original No Mercy image sequence, including holds, dissolves and the loop point. A music-only assignment keeps that sequence. A Revenge wrestler uses the WCW, Hollywood or Wolfpac emblem specified by the catalogue. DDP uses WCW. A finished movie returns to the underlying reel if available. See [the venue list](../../docs/megamix-test-4.6.md#screen-placement).

## Revenge theme fallback

A playable local audio assignment takes priority, followed by the audio
from a local movie. With no playable soundtrack, an imported Revenge
wrestler uses one of the two entrance sequences from the installed US
cartridge. Every new profile gets a random value in
`megamix/revenge-music.seed`. The roster ID and this value select the
track. Attires, match order, restarts and additions to the roster keep
the same assignment. Two wrestlers can draw the same song. A read-only
profile without a seed uses the roster ID alone.

The US Revenge music dispatcher at 8000E55C maps tracks 10 and 11
(hex) to files 214 and 215. The importer converts the sequence header
and channel offsets for No Mercy’s libmus player, preserving the
instrument envelopes and note streams. Expansion space 80750000
through 80758FFF holds the bank and two independent sequence buffers.
The guest reads compressed sample blocks on demand through a separate
PI window at cartridge offset 03000000. The original cartridge images
stay unchanged. No exported songs or samples are required.

The dispatcher shares the game’s normal music handle, fades and skip
logic. The playback log records the fallback number and handle even
when decoded media replaces the theme in the mixer. Only music voices
are suppressed while that media has audio. Keep crowd and effect
voices active. A video without sound still gets a theme.

## Victory music

On replay, the game selects the winning participant before it looks up the theme byte at `800DBB40`. The hook uses that live ID and attire for an audio-only request. It starts once, even when the winner was also the last run-in. Without playable local audio, DDP uses his assigned Revenge fallback and a stock wrestler keeps their game theme. Exit the match to clear the selection. Test DDP and The Rock in both orders with distinct tracks.

## Royal Rumble

The opening entrances use the normal walkout system. Later entrants use the game's short run-in. Each run-in looks up the incoming wrestler and Type in the same catalogue as the launcher. It plays the assigned audio or the soundtrack from a local video, leaving the action on screen. A missing or undecodable track leaves the game audio available. The music follows the game's return to the match track, including the short stretch after the slide. A new entrant or leaving the match also clears the previous track.

For a check, assign distinct tracks to two wrestlers and place them fifth and sixth. Leave the seventh unassigned. Listen for the game track returning between entries, then for the seventh wrestler's original theme. The log prints the requested run-in ID, Type and media key. A separate `Starting` line confirms when the mixer has external audio.

## Legacy filenames

| Wrestler | Movie name | Reference | Screen |
| --- | --- | --- | --- |
| Tazz | `tazz.mp4` | [XXgQaazs1ho](https://www.youtube.com/watch?v=XXgQaazs1ho) | Venue screens and optional Z viewer |
| Kane | `kane.mp4` | [F5oqkXd_-ks](https://www.youtube.com/watch?v=F5oqkXd_-ks) | Venue screens and optional Z viewer |
| DDP | `ddp.mp4` | [QxuVYgf5Trk](https://www.youtube.com/watch?v=QxuVYgf5Trk) | Venue screens and optional Z viewer, including legacy clips |

## Command-line installation for the original three entrances

Close the game first. From the extracted game folder, use one command per wrestler. Replace the example paths with your own.

```sh
python3 media_import.py tazz --file "$HOME/Videos/Tazz.mp4"
python3 media_import.py kane --file "$HOME/Videos/Kane.webm"
python3 media_import.py ddp --file "$HOME/Videos/DDP.mkv"
```

Alternatively, use `./NoMercyRecompiled --config-dir` to locate the active profile. Place clips in `megamix/media/` inside that folder. If Steam sets a different `APP_FOLDER_PATH`, pass the matching profile folder with `--profile PATH`.

- Supported video extensions are `.mp4`, `.webm`, `.mkv`, `.m4v`, `.mov` and `.avi`. Use lowercase extensions. Either the wrestler's short name or the exact reference ID works as a filename stem.
- The movie soundtrack is used automatically. An optional `.flac`, `.wav`, `.ogg`, `.opus`, `.mp3`, `.m4a` or `.aac` with the same stem takes precedence. Audio can be installed on its own. The decoder needs support for the codec inside each file.
- Existing files are kept. To replace or remove a clip, move its existing file out of the directory first. Check both the short name and reference ID.
- If launching from Steam, make sure its environment can see `ffmpeg`. For decoder diagnostics, run `NM_MEDIA_LOG=1 ./NoMercyRecompiled --start`.

## Optional public video import

Copy the HTTPS YouTube or youtu.be link for an individual video that you have permission to download. Click **YouTube** on the wrestler’s row. The launcher shows the video ID and edition before you choose **Music only** or **Import video**. The helper needs Python 3, yt-dlp and FFmpeg. The latter two should be available in the game’s PATH. The importer stages a local MKV or extracts a FLAC under `megamix/downloads`. Repeated imports reuse the file. Use **Cancel** to stop a transfer. Assignments change on disk only after **Save & close**. A music override remains in force until you clear it.

If you have permission to download the linked clips and current `yt-dlp` and `ffmpeg` commands are already installed, the following command requests the three references. For one clip, replace `all` with the wrestler's short name.

```sh
python3 media_import.py all --from-youtube
```

The helper does not use browser cookies or login credentials. Source availability, network restrictions, codec support and the local downloader version can prevent an import. If that happens, use a local copy. The launcher checks the video stream for movie assignments and the audio stream for music assignments. The helper stages each file in the destination directory and uses a hard link for the final, non-overwriting install.

## How it works

The host sends the active entrance name and video cue to `media::select`. Repeated selections preserve the clock. Ending the full-screen cue lets the walkout use the rest of the soundtrack. Selecting a different wrestler, skipping or ending the entrance discards the prior session.

Two worker threads invoke FFmpeg with argument arrays and locally restricted inputs. They decode stereo PCM at 48 kHz and a 30 FPS RGBA image sequence into bounded queues. The audio callback resamples to the game device rate and supplies the presentation clock, allowing 30, 60 and 120 FPS output to share one timeline. Video retains its source aspect ratio inside a 1280×720 canvas shared by both surfaces. Raising the game's framerate does not add motion to a low-rate source.

The RAW arena and entrance close-up use different meshes, `057B` and `0AA7`. Their 64×64 CI4 tiles are identical, including palettes `081D` and `0E32`. Both map the square texture across a 2:1 screen. The upload worker fits each movie image to that physical shape while preserving the truss, crowd, lighting, occlusion and original UVs. The side displays and ring aprons retain their artwork.

On RAW, `rt64_rdp_tmem.cpp.patch` recognizes the stock RT64 v5 tile key `f0e93246a3d6fbbe` before texture deduplication. `panel.h` assigns a distinct key per decoded image. A bounded queue holds the immutable frame until RT64 can upload the 640×640 replacement. The full-screen overlay reads the same clock and frame. When the entrance ends, the original key returns. Guest memory and the original texture stay intact. Static texture packs can replace the resting logo. Their filename and legacy-hash lookups are skipped for live movie frames, and a texture dump still records just the original tile. An arena mod that changes the physical screen or its TMEM data can prevent this match. Set `NM_MEDIA_LOG=1` to see RAW Titantron uploads.

The other venues have their own tile keys for arena and close stage views. The SummerSlam display shares texture space with the truss. Survivor Series reuses one page on mirrored faces, so its two sides need different samples. The panel code preserves the surrounding sign and crops each part from a common frame. The original reel is read from the selected ROM table by `stage_movie.h` and advances on guest ticks, even when Z is closed. The two-cartridge test reads all 58 entries, including 42 playable reels with 1,115 cues. It alternates both viewer states over 900 ticks per reel.

On USA Rev 1, the game's volume setter at `0x80027884` matches a voice's handle at offset `0x44` before updating volume at `0x9E`. The generated-code hook at `0x800288BC` filters the corresponding music handles only when replacement audio is ready. It leaves RDRAM, the underlying track IDs, crowd and effect voices alone. Existing conversion mods with a separate external music player may have their own independent audio.

## Checks

- Try an entrance before installing any clips, then try a local movie with its own audio. Check the cut back to the walk and listen for duplicate music.
- Compare the same clip at 60 and 120 FPS. Check aspect ratio, pause and resume, volume adjustment and a fast skip into the next entrance.
- On RAW, watch the large centre panel during the arena shot and after using Z. Look for a continuous movie timeline across cuts, both with and without RT. Skip the entrance and check that the RAW logo returns.
- With DDP, check for the theme and normal game crowd. Nitro has no stage screen. Check that Z can play the same `ddp.mp4` that appears on RAW. A separate `ddp.flac` or `ddp.wav` overrides audio embedded in that movie.
- For source builds, run `sh linux/megamix/media_test.sh` to generate disposable test patterns and exercise the decoder without a ROM or GPU.
