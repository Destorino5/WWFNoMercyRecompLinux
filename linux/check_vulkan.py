#!/usr/bin/env python3
"""Run the bundled Quick Match with Vulkan RT and with raster lighting in a temporary profile."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile


def check(binary, rom, duration, profile, enabled, *, sampling="Adaptive", samples=(1, 1), ultra=False):
    env = os.environ.copy()
    for key in list(env):
        if key.startswith(("WCW_RT", "WCW_HDR", "WCW_SETTINGS_STRESS", "WCW_VPADS")) or key == "AKI_CONVERSION":
            del env[key]
    env.update(APP_FOLDER_PATH=str(profile), WCW_QUIT_AFTER=str(duration), WCW_RT_LOG="1")
    if not enabled:
        env["WCW_RT"] = "0"
    mode = "Enhanced RT" if enabled else "Forced raster"
    if ultra:
        mode = "Ultra " + sampling
    args = ["--rom", str(rom)] if enabled and not ultra else ["--start"]
    result = subprocess.run([binary, *args], env=env, cwd=profile, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, errors="replace", timeout=duration + 90)
    log = result.stdout
    for line in log.splitlines():
        if line.startswith(("[linux graphics]", "[wcw rt] Vulkan", "Device Name:", "[wcw rt] venue:", "Validation Error:")):
            print(mode, line)
    if "Validation Error:" in log:
        start = log.index("Validation Error:")
        raise RuntimeError(mode + " failed Vulkan validation.\n" + log[start:start + 2200])
    if result.returncode or "recomp::start returned" not in log:
        raise RuntimeError(mode + " failed.\n" + log[:1800] + "\n" + log[-900:])
    dispatched = "Vulkan trace dispatched" in log
    if "Vulkan output=SDR, HDR requested=no" not in log:
        raise RuntimeError(mode + " did not preserve the saved SDR output.")
    if "StorageImage-FormatMismatch" in log:
        raise RuntimeError(mode + " used an incompatible Vulkan image or buffer view.")
    if enabled:
        quality = 3 if ultra else 1
        if not dispatched or "[wcw rt] build #" not in log or f"quality {quality})" not in log:
            raise RuntimeError(mode + " did not trace the scene at the saved quality.")
        policy = "reuse" if sampling == "Reuse" else "every pose"
        if f"lighting=ray tracing ({policy})" not in log:
            raise RuntimeError(mode + " chose the wrong lighting update policy.")
        if f"Vulkan sampling {sampling} (shadow {samples[0]}, AO {samples[1]})" not in log:
            raise RuntimeError(mode + " used the wrong ray counts.")
    elif dispatched or "Vulkan ray queries disabled by WCW_RT=0" not in log:
        raise RuntimeError("Raster override failed.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--binary", type=Path,
                        default=Path(__file__).resolve().parents[1] / "build-linux/NoMercyRecompiled")
    parser.add_argument("--seconds", type=int, default=30)
    parser.add_argument("--sampling", action="store_true",
                        help="Check all Ultra sampling modes at 120 FPS and both adaptive budgets at 30 and 60.")
    args = parser.parse_args()
    binary = args.binary.resolve(strict=True)
    rom = args.rom.resolve(strict=True)
    if (binary.parent / "portable.txt").exists():
        parser.error("Use a build without portable.txt so this test can isolate saves.")
    if args.seconds < 10:
        parser.error("Allow at least 10 seconds for each run.")
    with tempfile.TemporaryDirectory(prefix="nomercy-vulkan-") as directory:
        profile = Path(directory)
        env = dict(os.environ, APP_FOLDER_PATH=str(profile))
        actual = subprocess.check_output([binary, "--config-dir"], env=env, cwd=profile, text=True)
        if Path(actual.strip()) != profile:
            raise RuntimeError("The test profile did not resolve to the temporary directory.")
        (profile / "mod_config").mkdir()
        (profile / "mod_config/aki_quickmatch.json").write_text(json.dumps({
            "mod_id": "aki_quickmatch", "mod_version": "0.1.0",
            "storage": {"enabled": True, "venue": "No Mercy"}}))
        (profile / "graphics.json").write_text(json.dumps({
            "graphics_preset": "EnhancedRayTracing", "rt_option": "On", "rt_quality_option": "Balanced",
            "res_option": "Original", "wm_option": "Windowed", "ar_option": "Expand",
            "rr_option": "Manual", "rr_manual_value": 60, "msaa_option": "MSAA4X",
            "ds_option": 0, "ss_option": 0, "api_option": "Auto", "hr_option": "Clamp16x9",
            "hpfb_option": "Off", "texture_edges_option": "Original", "developer_mode": False,
            "hdr_option": "Off", "hdr_custom_nits": 200, "hdr_picture": "Auto",
            "crt_beam_option": "Off", "crt_colors_option": "USA", "crt_filter_option": "Off",
            "crt_signal_option": "Composite"}))
        check(binary, rom, args.seconds, profile, True)
        check(binary, rom, args.seconds, profile, False)
        if args.sampling:
            settings = profile / "graphics.json"
            graphics = json.loads(settings.read_text())
            graphics.update(graphics_preset="Custom", rt_option="On", rt_quality_option="Ultra")
            for rate, mode, counts in (
                ("Smooth2x", "Adaptive", (1, 2)), ("Smooth2x", "Full", (4, 8)),
                ("Smooth2x", "Reuse", (4, 8)), ("Manual", "Adaptive", (2, 4)),
                ("Original", "Adaptive", (4, 8)), ("Smooth2x", "Steady", (1, 2)),
                ("Manual", "Steady", (2, 4)), ("Original", "Steady", (4, 8)),
            ):
                graphics["rr_option"] = "Manual" if rate == "Smooth2x" else rate
                graphics["rr_interpolation"] = "2X" if rate == "Smooth2x" else "Off"
                graphics["rt_updates"] = mode
                settings.write_text(json.dumps(graphics))
                check(binary, rom, args.seconds, profile, True, sampling=mode, samples=counts, ultra=True)
    print("Vulkan ray queries and the raster override passed.")


if __name__ == "__main__":
    main()
