#!/usr/bin/env python3
"""Install local media or fetch a video chosen in the launcher or CLI.

Use the network option only for clips you have permission to download. No
downloads run inside the game. If a source requires login or is restricted,
use a local copy instead. No browser profile or credentials are read.
"""
import argparse
import os
import re
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

REFERENCES = {"tazz": "XXgQaazs1ho", "kane": "F5oqkXd_-ks", "ddp": "QxuVYgf5Trk"}
MOVIE = (".mp4", ".webm", ".mkv", ".m4v", ".mov", ".avi")
SOUND = (".flac", ".wav", ".ogg", ".opus", ".mp3", ".m4a", ".aac")


def profile_path(profile):
    if profile:
        return profile.expanduser().resolve()
    exe = Path(__file__).resolve().with_name("NoMercyRecompiled")
    if not exe.is_file():
        raise ValueError("Run the packaged script beside NoMercyRecompiled or use --profile PATH.")
    result = subprocess.run([str(exe), "--config-dir"], capture_output=True, text=True, timeout=12)
    folder = Path(result.stdout.strip())
    if result.returncode or not folder.is_absolute():
        raise ValueError("The launcher could not report the active profile. Use --profile PATH.")
    return folder


def existing(folder, name, extensions):
    return next((path for stem in (name, REFERENCES[name]) for ext in extensions
                 if (path := folder / (stem + ext)).exists()), None)


def fetch(video_id, stage):
    url = "https://www.youtube.com/watch?v=" + video_id
    cmd = ["yt-dlp", "--ignore-config", "--no-plugin-dirs", "--no-cache-dir",
           "--no-playlist", "--no-overwrites", "--abort-on-unavailable-fragments",
           "--retries", "1", "--fragment-retries", "1", "--socket-timeout", "20",
           "--no-progress", "--max-filesize", "512M",
           "--format", "bv[height<=1080][vcodec^=vp9]+ba[acodec=opus]/bv[height<=1080]+ba/b[height<=1080]",
           "--merge-output-format", "mkv", "--remux-video", "mkv",
           "--output", "clip.%(ext)s", "--", url]
    result = subprocess.run(cmd, cwd=stage, timeout=600)
    output = stage / "clip.mkv"
    if result.returncode or not output.is_file():
        raise ValueError("Public video unavailable or download failed. Supply a local copy with --file.")
    return output


def verify(source, audio_only, needs_both):
    for stream in (["a"] if audio_only else ["V", "a"] if needs_both else ["V"]):
        probe = (["-frames:a", "1", "-ac", "1", "-ar", "8000", "-f", "s16le"]
                 if stream == "a" else
                 ["-frames:v", "1", "-vf", "scale=2:2", "-pix_fmt", "rgba", "-f", "rawvideo"])
        result = subprocess.run(
            ["ffmpeg", "-hide_banner", "-loglevel", "error", "-nostdin", "-xerror",
             "-protocol_whitelist", "file", "-format_whitelist",
             "mov,mp4,m4a,3gp,3g2,mj2,matroska,webm,avi,mp3,wav,ogg,flac,aac",
             "-i", str(source), "-map", "0:" + stream + ":0", *probe, "pipe:1"],
            stdout=subprocess.PIPE, timeout=30)
        if result.returncode or not result.stdout:
            kind = "audio" if stream == "a" else "video"
            raise ValueError(f"FFmpeg could not decode the {kind} stream. Check the file and installed codecs.")


def install(folder, name, local):
    if local:
        local = local.expanduser().resolve(strict=True)
        if not local.is_file() or local.suffix.lower() not in MOVIE + SOUND:
            raise ValueError("Choose a supported local video or audio file. See media.md.")
    audio_only = bool(local and local.suffix.lower() in SOUND)
    current = existing(folder, name, SOUND if audio_only else MOVIE)
    if current:
        print(f"{name} already installed, keeping {current}")
        return
    with tempfile.TemporaryDirectory(dir=folder, prefix=".incoming-") as tmp:
        stage = Path(tmp)
        if local:
            source = stage / ("clip" + local.suffix.lower())
            shutil.copyfile(local, source)
        else:
            source = fetch(REFERENCES[name], stage)
        if not source.stat().st_size:
            raise ValueError("The selected file is empty.")
        verify(source, audio_only, not local)
        dest = folder / (name + source.suffix)
        # Staging on the same filesystem makes the final link atomic. An
        # existing destination always wins, even during simultaneous imports.
        os.link(source, dest)
        print(f"Installed {dest}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("name", choices=[*REFERENCES, "all"])
    parser.add_argument("--profile", type=Path, help="Profile folder reported by NoMercyRecompiled --config-dir")
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--file", type=Path, help="Local film or audio-only file")
    mode.add_argument("--from-youtube", action="store_true",
                      help="Fetch the specified public video if you have permission")
    args = parser.parse_args()
    if args.name == "all" and args.file:
        parser.error("Choose tazz, kane or ddp with --file.")
    if not shutil.which("ffmpeg"):
        parser.error("FFmpeg is required to validate and play local clips. Install it before importing.")
    if args.from_youtube and not shutil.which("yt-dlp"):
        parser.error("The network option requires yt-dlp. You can import a local copy with --file.")
    try:
        folder = profile_path(args.profile) / "megamix" / "media"
        folder.mkdir(mode=0o700, parents=True, exist_ok=True)
    except (OSError, subprocess.SubprocessError, ValueError) as err:
        parser.error(str(err))
    failed = False
    for name in (REFERENCES if args.name == "all" else [args.name]):
        try:
            install(folder, name, args.file)
        except (OSError, subprocess.SubprocessError, ValueError) as err:
            print(f"{name} import failed. {err}", file=sys.stderr)
            failed = True
    return int(failed)


if __name__ == "__main__":
    if len(sys.argv) == 4 and sys.argv[1] in ("--stage-clip", "--stage-music"):
        # The launcher owns the staging directory, cancellation and commit.
        video_id, directory = sys.argv[2], Path(sys.argv[3])
        if not re.fullmatch(r"[a-zA-Z0-9_-]{11}", video_id) or not directory.is_dir():
            raise SystemExit(2)
        if not all(shutil.which(tool) for tool in ("yt-dlp", "ffmpeg")):
            raise SystemExit(3)
        try:
            source = fetch(video_id, directory)
            if sys.argv[1] == "--stage-music":
                song = directory / "clip.flac"
                subprocess.run(["ffmpeg", "-nostdin", "-loglevel", "error", "-n",
                                "-protocol_whitelist", "file", "-i", str(source), "-map", "0:a:0",
                                "-vn", "-ac", "2", "-c:a", "flac", str(song)], check=True, timeout=90)
                verify(song, True, False)
            else:
                verify(source, False, True)
        except (ValueError, OSError, subprocess.SubprocessError) as err:
            print(err, file=sys.stderr)
            raise SystemExit(1)
    else:
        raise SystemExit(main())
