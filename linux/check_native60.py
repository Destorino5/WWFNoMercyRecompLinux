#!/usr/bin/env python3
"""Compare game state and renderer cadence across isolated Quick Match profiles."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile

from build import BUILD, check_rom


def run_match(binary, rom, seconds, enabled, doubled=False):
    with tempfile.TemporaryDirectory(prefix="nomercy-60-") as tmp:
        profile = Path(tmp)
        env = {k: v for k, v in os.environ.items()
               if not k.startswith(("NM_NATIVE_60", "WCW_", "AKI_CONVERSION"))}
        env.update(APP_FOLDER_PATH=tmp, WCW_QUIT_AFTER=str(seconds), WCW_RT="0", NM_NATIVE_60_LOG="1")
        actual = subprocess.check_output([binary, "--config-dir"], env=env, cwd=profile, text=True)
        if Path(actual.strip()) != profile:
            raise RuntimeError("Could not isolate the game profile. Check for portable.txt.")
        (profile / "wwf.nomercy.us.z64").write_bytes(rom)
        (profile / "mod_config").mkdir()
        (profile / "mod_config/aki_quickmatch.json").write_text(json.dumps({
            "mod_id": "aki_quickmatch", "mod_version": "0.1.0",
            "storage": {"enabled": True, "venue": "No Mercy",
                        "match": "Singles A", "length": "1 minute (game)"}}))
        rate = "Manual" if enabled else "Original"
        base = 60 if enabled else 30
        multiplier = "2X" if doubled else "Off"
        target = base * (2 if doubled else 1)
        settings = profile / "graphics.json"
        settings.write_text(json.dumps({
            "graphics_preset": "Custom", "rt_option": "Off", "rt_quality_option": "Balanced",
            "res_option": "Original", "wm_option": "Windowed", "ar_option": "Original",
            "rr_option": rate, "rr_interpolation": multiplier, "msaa_option": "None",
            "ds_option": 0, "ss_option": 0, "api_option": "Auto", "hr_option": "Clamp16x9",
            "hpfb_option": "Off", "texture_edges_option": "Original", "developer_mode": False,
            "hdr_option": "Off", "hdr_custom_nits": 200, "hdr_picture": "Auto",
            "crt_beam_option": "Off", "crt_colors_option": "USA", "crt_filter_option": "Off",
            "crt_signal_option": "Composite"}))
        args = [binary, "--start"]
        if enabled:
            # Force every eligible extra draw, even on a software Vulkan device.
            env["NM_NATIVE_60_FIXED"] = "1"
        env["WCW_HFR_LOG"] = "1"
        result = subprocess.run(args, env=env, cwd=profile, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, text=True, errors="replace", timeout=seconds + 90)
        if result.returncode or "recomp::start returned" not in result.stdout or "Validation Error:" in result.stdout:
            raise RuntimeError("Game failed to exit cleanly.\n" + result.stdout[-1800:])
        saved = json.loads(settings.read_text())
        if (saved["rr_option"], saved["rr_interpolation"]) != (rate, multiplier):
            raise RuntimeError("Saved framerate or interpolation changed.")
        expected = f"base={base} interpolation={multiplier} target={target}"
        if expected not in result.stdout:
            raise RuntimeError(f"Missing graphics configuration {expected}.")
        rows = []
        rates = []
        for line in result.stdout.splitlines():
            if line.startswith("[match]") and rows:
                break
            if line.startswith("[wcw hfr]") and rows:
                rates.append(line)
            if line.startswith("[n60] "):
                rows.append(line.split())
        if len(rows) < 120:
            raise RuntimeError(f"Only {len(rows)} match updates. Increase --seconds or check Quick Match.")
        # The first one-second sample can span the transition from the entrance.
        if len(rates) < 2:
            raise RuntimeError("No complete frame-rate sample during the match.")
        generated = False
        for line in rates[1:]:
            if ", 0.0 interpolated/s, max 1 per game frame" in line:
                continue
            if not doubled or ", max 2 per game frame" not in line:
                raise RuntimeError(f"Unexpected renderer cadence in {expected}. {line}")
            generated |= ", 0.0 interpolated/s" not in line
        if doubled and not generated:
            raise RuntimeError(f"No generated frames for {expected}. Check the display refresh rate.")
        if not enabled and any(row[4] != "2" for row in rows):
            raise RuntimeError("Unexpected additional match draw at 30 FPS.")
        print(f"{expected} passed ({len(rows)} game updates).")
        return rows


def game_state(row):
    # Original game tick and counter, P1 pose and root X/Z, flags and venue.
    return row[1], row[3], row[6], *row[8:]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--binary", type=Path, default=BUILD / "NoMercyRecompiled")
    parser.add_argument("--seconds", type=int, default=20, help="Wall time per run")
    parser.add_argument("--all-modes", action="store_true",
                        help="Also verify 30 + 2X and 60 + 2X on a 120 Hz or faster display.")
    args = parser.parse_args()
    binary = args.binary.resolve(strict=True)
    if args.seconds < 10 or (binary.parent / "portable.txt").exists():
        parser.error("Use at least 10 seconds and a build without portable.txt.")
    rom = check_rom(args.rom)
    original = run_match(binary, rom, args.seconds, False)
    test = run_match(binary, rom, args.seconds, True)
    if args.all_modes:
        for enabled, baseline in ((False, original), (True, test)):
            doubled = run_match(binary, rom, args.seconds, enabled, True)
            for i, (a, b) in enumerate(zip(baseline, doubled)):
                if game_state(a) != game_state(b) or a[4:6] != b[4:6]:
                    raise RuntimeError(f"Interpolation changed update {i + 1}.\n{a}\n{b}")
    n = min(len(test), len(original))
    extra = distinct = 0
    for i, (a, b) in enumerate(zip(original, test)):
        if a[4] != "2" or game_state(a) != game_state(b):
            raise RuntimeError(f"Match diverged on update {i + 1}.\n{a}\n{b}")
        if b[4] == "1":
            extra += 1
            if i and b[5] not in (a[6], original[i - 1][6]):
                distinct += 1
    if extra < n * 0.9 or distinct < extra * 0.8:
        raise RuntimeError(f"Too few extra poses ({distinct} distinct, {extra} submitted in {n} updates).")
    print(f"{n} original updates matched. {distinct}/{extra} extra P1 poses differ from both neighbours.")


if __name__ == "__main__":
    main()
