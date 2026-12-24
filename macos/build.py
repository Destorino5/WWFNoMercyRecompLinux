#!/usr/bin/env python3
"""Use the shared USA Rev 1 recompiler pipeline with the Apple silicon target."""
import argparse
import os
from pathlib import Path
import platform
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "linux"))
import build as common


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("rom", type=Path)
    p.add_argument("--art", type=Path, help="Optional local Test 12.5 assets/megamix folder")
    p.add_argument("-j", "--jobs", type=int, default=min(6, os.cpu_count() or 2))
    p.add_argument("--generate-only", action="store_true", help="Only create native tools and game units")
    args = p.parse_args()
    if args.jobs < 1:
        p.error("Use a positive job count")
    if not args.generate_only and (sys.platform != "darwin" or platform.machine() != "arm64"):
        p.error("For a cross build, use --generate-only and the toolchain steps in macos/README.md")
    rom = common.check_rom(args.rom.resolve())
    build = ROOT / "build-macos"
    common.BUILD = build
    common.TOOLS = build / "toolchain"
    common.GENERATED = build / "generated"
    build.mkdir(exist_ok=True)
    os.environ.setdefault("CC", "clang")
    os.environ.setdefault("CXX", "clang++")
    common.build_tools(args.jobs)
    common.generate(rom)
    if args.generate_only:
        return
    common.compile_targets(ROOT, build, args.jobs, (common.GAME,),
                           "-DNOMERCY_GENERATED_DIR=" + str(common.GENERATED),
                           "-DCMAKE_OSX_ARCHITECTURES=arm64", "-DCMAKE_OSX_DEPLOYMENT_TARGET=14.0")
    cmd = [sys.executable, ROOT / "macos/package.py", build / common.GAME,
           "--output", build / "NoMercyRecompiled-Megamix-Test12.5-macOS-arm64-r2.zip"]
    if args.art:
        cmd.extend(["--art", args.art.resolve()])
    subprocess.run(cmd, check=True)


if __name__ == "__main__":
    main()
