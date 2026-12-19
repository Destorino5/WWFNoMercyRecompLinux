#!/usr/bin/env python3
"""Build the native x86-64 Linux port locally from your own USA Rev 1 dump."""

import argparse
import filecmp
import hashlib
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build-linux"
TOOLS = BUILD / "toolchain"
GENERATED = BUILD / "generated"
GAME = "NoMercyRecompiled"
CLI_REV = "ffb39cdad1da5de07eaaa48bd1db4a89a7986771"
ROM_SHA1 = "91cee3d096f4a76644d8b35b9aead6448909abd1"
ROM_SIZE = 32 * 1024 * 1024
PIPELINE = ("fix_stumps", "fix_switches", "fix_jraddend", "fix_backbranches",
            "fix_selfentry", "readd_hand_edits", "audit_coresidency")


def check_rom(path):
    """Return canonical big-endian bytes without changing the supplied file."""
    if zipfile.is_zipfile(path):
        with zipfile.ZipFile(path) as archive:
            entries = [e for e in archive.infolist()
                       if Path(e.filename).suffix.lower() in (".z64", ".v64", ".n64")
                       and e.file_size == ROM_SIZE]
            if len(entries) != 1:
                raise ValueError("Expected one 32 MiB N64 dump inside the ZIP.")
            data = archive.read(entries[0])
    else:
        if path.stat().st_size != ROM_SIZE:
            raise ValueError("Expected a 32 MiB USA Rev 1 dump.")
        data = path.read_bytes()
    if data[:4] == bytes.fromhex("37804012"):
        # v64 swaps adjacent bytes.
        swapped = bytearray(len(data))
        swapped[0::2], swapped[1::2] = data[1::2], data[0::2]
        data = bytes(swapped)
    elif data[:4] == bytes.fromhex("40123780"):
        swapped = bytearray(len(data))
        for i in range(4):
            swapped[i::4] = data[3-i::4]
        data = bytes(swapped)
    if hashlib.sha1(data).hexdigest() != ROM_SHA1:
        raise ValueError("Wrong ROM. Use WWF No Mercy (USA, Rev 1), SHA-1 " + ROM_SHA1)
    return data


def run(*command, cwd=ROOT):
    subprocess.run(command, cwd=cwd, check=True)


def compile_targets(source, output, jobs, targets, *options):
    run("cmake", "-S", source, "-B", output, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
        "-DCMAKE_POLICY_VERSION_MINIMUM=3.5", *options)
    run("cmake", "--build", output, "--parallel", str(jobs), "--target", *targets)


def build_tools(jobs):
    source = TOOLS / "N64Recomp"
    if not (source / ".git").is_dir():
        run("git", "clone", "--no-checkout", "https://github.com/N64Recomp/N64Recomp.git", source)
    run("git", "checkout", "--detach", CLI_REV, cwd=source)
    run("git", "submodule", "update", "--init", "--recursive", cwd=source)
    compile_targets(source, TOOLS / "bin", jobs, ("N64RecompCLI", "RSPRecomp"))


def generate(rom):
    # All scripts expect the original layout. Run them in a disposable directory
    # so neither the ROM nor a half-repaired set of functions pollutes the checkout.
    with tempfile.TemporaryDirectory(dir=BUILD) as tmp:
        work = Path(tmp)
        (work / "nomercy.z64").write_bytes(rom)
        shutil.copy(ROOT / "nomercy.toml", work)
        (work / "syms").symlink_to(ROOT / "syms", target_is_directory=True)
        for folder in ("tools", "RecompiledFuncs", "rsp"):
            (work / folder).mkdir()
        shutil.copy(ROOT / "rsp/nomercy_audio.toml", work / "rsp")
        compiler = TOOLS / "bin/N64Recomp"
        run(compiler, "nomercy.toml", cwd=work)
        run(TOOLS / "bin/RSPRecomp", "rsp/nomercy_audio.toml", cwd=work)
        for name in PIPELINE:
            script = shutil.copy(ROOT / "tools" / (name + ".py"), work / "tools")
            run(sys.executable, script, cwd=work)
        run(sys.executable, ROOT / "tools/romhack/list_repaired_functions.py",
            "--recompiler", compiler, cwd=work)

        # Preserve mtimes of unchanged files so a rebuild can reuse Ninja objects.
        for folder in ("RecompiledFuncs", "rsp"):
            dest = GENERATED / folder
            dest.mkdir(parents=True, exist_ok=True)
            for old in dest.glob("funcs_*.c"):
                if not (work / folder / old.name).exists():
                    old.unlink()
            for new in (work / folder).iterdir():
                if new.suffix == ".toml":
                    continue
                old = dest / new.name
                if not old.exists() or not filecmp.cmp(new, old, shallow=False):
                    new.replace(old)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path, nargs="?", default=ROOT / "nomercy.z64",
                        help="USA Rev 1 .z64, .n64, .v64 or ZIP (default: nomercy.z64)")
    parser.add_argument("-j", "--jobs", type=int, default=min(6, os.cpu_count() or 2))
    parser.add_argument("--crt-package", type=Path, help="Pinned Arch librashader package (see linux/README.md)")
    args = parser.parse_args()
    if sys.platform != "linux" or platform.machine() != "x86_64" or args.jobs < 1:
        parser.error("Use x86-64 Linux and a positive job count.")
    rom = check_rom(args.rom)
    os.environ.setdefault("CC", "clang")
    os.environ.setdefault("CXX", "clang++")
    for tool in ("cmake", "ninja", "git", "patch", "pkg-config", os.environ["CC"], os.environ["CXX"]):
        if not shutil.which(tool):
            parser.error("Missing tool: " + tool)
    run("git", "submodule", "update", "--init", "--recursive")
    build_tools(args.jobs)
    generate(rom)
    compile_targets(ROOT, BUILD, args.jobs, (GAME,), "-DNOMERCY_GENERATED_DIR=" + str(GENERATED))
    run(BUILD / GAME, "--help")
    from package import package
    package(ROOT, BUILD, args.crt_package)


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, zipfile.BadZipFile, subprocess.CalledProcessError) as exc:
        sys.exit("Build failed: " + str(exc))
