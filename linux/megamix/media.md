# Megamix entrance media

The game reads optional local files. It does not contact YouTube or bundle music and videos. Close the game before installing files and reopen it afterwards. Playback requires the `ffmpeg` command in the game's PATH. If a clip or decoder is unavailable, the game keeps its own entrance for that stream.

| Wrestler | Movie name | Reference | Screen |
| --- | --- | --- | --- |
| Tazz | `tazz.mp4` | [XXgQaazs1ho](https://www.youtube.com/watch?v=XXgQaazs1ho) | Full screen during the video cue |
| Kane | `kane.mp4` | [F5oqkXd_-ks](https://www.youtube.com/watch?v=F5oqkXd_-ks) | Full screen during the video cue |
| DDP | `ddp.mp4` | [QxuVYgf5Trk](https://www.youtube.com/watch?v=QxuVYgf5Trk) | In-world display only, requires a compatible arena |

## Using your own files

From the extracted game folder, use one command per wrestler. Replace the example paths with your own.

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

If you have permission to download the linked clips and current `yt-dlp` and `ffmpeg` commands are already installed, the following command requests the three references. For one clip, replace `all` with the wrestler's short name.

```sh
python3 media_import.py all --from-youtube
```

The helper does not use browser cookies or login credentials. Source availability, network restrictions, codec support and the local downloader version can prevent an import. If that happens, use a local copy. A download is only installed after FFmpeg decodes video and audio from the beginning of the file. The helper stages each file in the destination directory and uses a hard link for the final, non-overwriting install.

## How it works

The host sends the active entrance name and video cue to `media::select`. Repeated selections preserve the clock. Ending the full-screen cue lets the walkout use the rest of the soundtrack. Selecting a different wrestler, skipping or ending the entrance discards the prior session.

Two worker threads invoke FFmpeg with argument arrays and locally restricted inputs. They decode stereo PCM at 48 kHz and a 30 FPS RGBA image sequence into bounded queues. The audio callback resamples to the game device rate and supplies the presentation clock, allowing 30, 60 and 120 FPS output to share one timeline. Video retains its source aspect ratio inside a 1280×720 canvas for Tazz and Kane or a 640×360 canvas for an in-world display. Raising the game's framerate does not add motion to a low-rate source.

The UI presentation hook uploads a texture once per changed full-screen image. The arena code consumes a separate immutable frame for DDP. The in-world result is limited by the receiving display's geometry and texture format. DDP never falls back to a full-screen overlay.

On USA Rev 1, the game's volume setter at `0x80027884` matches a voice's handle at offset `0x44` before updating volume at `0x9E`. The generated-code hook at `0x800288BC` filters the corresponding music handles only when replacement audio is ready. It leaves RDRAM, the underlying track IDs, crowd and effect voices alone. Existing conversion mods with a separate external music player may have their own independent audio.

## Checks

- Try an entrance before installing any clips, then try a local movie with its own audio. Check the cut back to the walk and listen for duplicate music.
- Compare the same clip at 60 and 120 FPS. Check aspect ratio, pause and resume, volume adjustment and a fast skip into the next entrance.
- With DDP, check that the camera still shows the arena throughout the walk. The video should appear only on a supported arena display.
- For source builds, run `sh linux/megamix/media_test.sh` to generate disposable test patterns and exercise the decoder without a ROM or GPU.
