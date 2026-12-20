#!/usr/bin/env python3
"""Exercise actual exhibitions in a disposable profile with two local cartridges."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile

from build import BUILD, check_rom

CARDS = {
    "raw": (0, "00000000"),
    "nitro": (1, "564e0001"),
    "kane,ddp,raw": (2, "00000000"),
    "ddp,rock,raw": (1, "00000000"),
    "rock,ddp,nitro": (2, "564e0001"),
    "rock,kane,nitro": (0, "564e0001"),
}


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def measure(log):
    """Use unforced Smooth + Off, omitting the first two seconds of the match."""
    result = log.split("[match] 60 (Smooth)", 1)[1]
    rows = [(int(us), int(kind)) for us, kind in
            re.findall(r"^\[n60\] \d+ (\d+) \d+ ([12]) ", result, re.MULTILINE)
            if int(us) >= 2_000_000]
    require(len(rows) >= 60, "Too few timed updates. Increase --seconds.")
    elapsed = (rows[-1][0] - rows[0][0]) / 1e6
    require(elapsed > 0, "Missing match timing")
    ticks = len(rows) - 1
    extras = sum(kind == 1 for _, kind in rows[1:])
    print(f"  {elapsed:.2f}s of match time, {ticks/elapsed:.2f} ticks/s, "
          f"{extras}/{ticks} extra poses, {(ticks+extras)/elapsed:.2f} draws/s")
    # One-second reports may straddle the transition into a match.
    rates = re.findall(r"^\[wcw hfr\] ([0-9.]+) presents/s, ([0-9.]+) interpolated/s", result, re.MULTILINE)[2:]
    require(rates and all(float(r[1]) == 0 for r in rates), "Check Off and WCW_HFR_LOG")
    print(f"  Mean of {len(rates)} renderer samples: "
          f"{sum(float(r[0]) for r in rates) / len(rates):.2f} presents/s")


def run(args):
    binary = args.binary.resolve(strict=True)
    source = args.revenge.resolve(strict=True)
    rom = check_rom(args.nomercy)
    initial = hashlib.sha256(source.read_bytes()).digest()
    with tempfile.TemporaryDirectory(prefix="megamixtest-") as directory:
        profile = Path(directory)
        env = {k: v for k, v in os.environ.items()
               if not k.startswith(("NM_", "WCW_", "AKI_CONVERSION"))}
        env.update(APP_FOLDER_PATH=directory, WCW_QUIT_AFTER=str(args.seconds),
                   WCW_RT="0", NM_NATIVE_60_LOG="1", WCW_HFR_LOG="1")
        cfg = subprocess.check_output([binary, "--config-dir"], text=True, cwd=profile, env=env)
        require(Path(cfg.strip()) == profile, "Could not isolate saves. Check for portable.txt.")
        (profile / "wwf.nomercy.us.z64").write_bytes(rom)
        saves = profile / "saves"
        saves.mkdir()
        original = saves / "wwf.nomercy.us.bin"
        marker = bytes(range(256)) * 512
        original.write_bytes(marker)
        donor = profile / "megamix/wcw.revenge.us.z64"

        def launch(*params, code=0):
            result = subprocess.run([binary, *params], env=env, cwd=profile, text=True,
                                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                    errors="replace", timeout=args.seconds + 70)
            require(result.returncode == code, f"{params}: exit {result.returncode}\n{result.stdout[-1400:]}")
            require(original.read_bytes() == marker, "The stock save changed")
            return result.stdout

        for bad in ("ddp,ddp,nitro", "ddp,tazz,raw,extra", "tazz,kane,other", "ddp"):
            launch("--megamix", bad, code=2)
        launch("--megamix", "nitro", code=1)
        wrong = profile / "invalid.z64"
        wrong.write_bytes(rom[:16 << 20])
        launch("--megamix", "nitro", "--revenge", wrong, code=1)
        require(not donor.exists(), "An invalid donor was installed")
        donor.parent.mkdir(exist_ok=True)
        donor.write_bytes(b"existing invalid file")
        launch("--megamix", "nitro", "--revenge", source, code=1)
        require(donor.read_bytes() == b"existing invalid file", "Existing donor was replaced")
        donor.unlink()
        print("Invalid cards, absent and invalid donors, overwrite guard passed")

        if args.full and not args.measure:
            # Exercise all sampled poses even if a software renderer misses VI.
            env["NM_NATIVE_60_FIXED"] = "1"
        if not args.full:
            presses = profile / "skip.txt"
            presses.write_text("".join(f"{sec} 1 a 250\n" for sec in range(5, args.seconds - 4)))
            env.update(WCW_VPADS="1", WCW_VPADS_SCRIPT=str(presses))

        for card, (guest, venue) in CARDS.items():
            if args.only and args.only != card:
                continue
            (profile / "graphics.json").write_text(json.dumps({
                "graphics_preset": "Custom", "rt_option": "Off", "rt_quality_option": "Balanced",
                "res_option": "Original", "wm_option": "Windowed", "ar_option": "Expand",
                "rr_option": "Manual", "rr_interpolation": "Off" if args.measure else "2X", "msaa_option": "None",
                "ds_option": 0, "ss_option": 0, "api_option": "Auto", "hr_option": "Clamp16x9",
                "hpfb_option": "Off", "texture_edges_option": "Original", "developer_mode": False,
                "hdr_option": "Off", "hdr_custom_nits": 200, "hdr_picture": "Auto",
                "crt_beam_option": "Off", "crt_colors_option": "USA", "crt_filter_option": "Off",
                "crt_signal_option": "Composite"}))
            params = ["--megamix", card]
            if (guest or venue!="00000000") and not donor.exists():
                params += ["--revenge", source]
            log = launch(*params)
            require("recomp::start returned" in log and "Validation Error" not in log, "Unclean shutdown")
            require("[match] 60 (Smooth)" in log and "[n60]" in log,
                    f"{card}: no Smooth gameplay updates. Try increasing --seconds.")
            require(f"arena {venue}" in log, "Wrong arena ID")
            if args.measure:
                measure(log)
            if args.full:
                for player in (1, 2):
                    seen = re.findall(rf"Entrance P{player} id=\w+ phase=(\d+) venue={venue}", log)
                    require(seen == list("34567"), f"{card}: incomplete entrance {player} {seen}")
                    segment = log.split(f"Entrance P{player} ", 1)[1].split(
                        f"Entrance P{player + 1} ", 1)[0]
                    for phase in "567":
                        poses = re.findall(rf"\[entrance60\] {phase} (\d) (\w+) (\w+)", segment)
                        extras = sum(b[0] == "1" for b in poses)
                        distinct = sum(b[0] == "1" and b[1] not in (a[2], b[2])
                                       for a, b in zip(poses, poses[1:]))
                        require(len(poses) > 20 and (args.measure or
                                (extras >= 0.85 * len(poses) and distinct > 10)),
                                f"{card} P{player} phase {phase}: {distinct} distinct, "
                                f"{extras} extra in {len(poses)} ticks")
                        print(f"  P{player} phase {phase}: {distinct}/{extras} distinct poses")
            if guest:
                m = re.search(rf"DDP P{guest} (\d+)/(\d+) actions", log)
                require(m and m[1] == m[2] and int(m[1]) >= 111, f"{card}: DDP actions missing")
                require(donor.stat().st_size == 16 << 20, "Missing donor")
                require(donor.read_bytes()[:4] == bytes.fromhex("80371240"), "Wrong byte order")
                require(f"DDP P{3-guest} " not in log, "DDP actions leaked onto the opponent")
            elif venue=="00000000":
                require(not donor.exists() and "DDP imported" not in log, "RAW needed a donor")
            else:
                require("DDP P" not in log, "Unexpected guest on a stock card")
            if "rock" in card:
                slot = 1 if card.startswith("rock,") else 2
                require(f"Entrance P{slot} id=00000001 phase=3 venue={venue} clip=rock" in log,
                        "Rock entrance identity lost")
            require((saves / "aki-megamix" / original.name).is_file(), "No separate exhibition save")
            print(card, "passed", "with both entrances" if args.full else "with skipped entrances")
        require(hashlib.sha256(source.read_bytes()).digest() == initial, "Source changed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("nomercy", type=Path)
    parser.add_argument("revenge", type=Path)
    parser.add_argument("--binary", type=Path, default=BUILD / "NoMercyRecompiled")
    parser.add_argument("--only", choices=CARDS)
    parser.add_argument("--seconds", type=int)
    parser.add_argument("--full", action="store_true", help="Watch both entrances instead of pressing A")
    parser.add_argument("--measure", action="store_true",
                        help="Report real-time Smooth + Off draws and presents with normal late-frame handling")
    args = parser.parse_args()
    if args.seconds is None:
        args.seconds = 150 if args.full else 45
    run(args)
