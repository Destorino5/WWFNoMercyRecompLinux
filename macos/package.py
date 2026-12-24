"""Build a private, ad hoc signed ZIP using only the explicit resource directories."""
import argparse
from pathlib import Path
import plistlib
import shutil
import struct
import sys
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
NAME = "NoMercyRecompiled"
ARCHIVE = "NoMercyRecompiled-Megamix-Test12.6-macOS-arm64.zip"
INFO = dict(CFBundleName=NAME, CFBundleDisplayName="No Mercy Recompiled",
            CFBundleIdentifier="io.github.destorino5.nomercyrecompiled",
            CFBundleExecutable=NAME, CFBundlePackageType="APPL",
            CFBundleInfoDictionaryVersion="6.0", CFBundleVersion="12.6.0",
            CFBundleShortVersionString="12.6.0", CFBundleIconFile="NoMercy.icns",
            CFBundleDevelopmentRegion="en", LSMinimumSystemVersion="14.0",
            LSApplicationCategoryType="public.app-category.sports-games",
            NSHighResolutionCapable=True, NSPrincipalClass="NSApplication",
            NSBluetoothAlwaysUsageDescription="Use Bluetooth game controllers for local play.")


def copy_art(folder, dest):
    # Never package a profile. The only external resources are the local test artwork.
    for pattern in ("*.png", "broadcast/*.plate", "broadcast/*.stage"):
        for image in folder.glob(pattern):
            if image.is_symlink() or not image.is_file():
                raise ValueError(image)
            target = dest / image.relative_to(folder)
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(image, target)


def prepare(args, base):
    app = base / (NAME + ".app")
    contents = app / "Contents"
    resources = contents / "Resources"
    exe = contents / "MacOS" / NAME
    exe.parent.mkdir(parents=True)
    resources.mkdir()
    with args.binary.open("rb") as source:
        if struct.unpack("<III", source.read(12))[:2] != (0xfeedfacf, 0x0100000c):
            raise ValueError("Expected a Mach-O arm64 executable")
    shutil.copyfile(args.binary, exe)
    exe.chmod(0o755)
    (contents / "Info.plist").write_bytes(plistlib.dumps(INFO))
    # Wrap the original 512px PNG in an ic09 chunk, preserving the exact pixels.
    png = (ROOT / "icons/app.png").read_bytes()
    if struct.unpack(">II", png[16:24]) != (512, 512):
        raise ValueError("Unexpected icon size")
    chunk = b"ic09" + struct.pack(">I", len(png) + 8) + png
    (resources / "NoMercy.icns").write_bytes(b"icns" + struct.pack(">I", len(chunk) + 8) + chunk)

    # Use the same tracked asset allowlist as the Linux package.
    sys.path.insert(0, str(ROOT / "linux"))
    from package import copy_tracked
    copy_tracked(ROOT, "assets", resources / "assets")
    if args.art:
        copy_art(args.art, resources / "assets/megamix")
    shutil.copyfile(ROOT / "recompcontrollerdb.txt", resources / "recompcontrollerdb.txt")
    shutil.copyfile(ROOT / "macos/ReadMe.txt", base / "ReadMe.txt")
    shutil.copyfile(ROOT / "docs/megamix-test-12.6.md", base / "Test12.6.md")
    notices = resources / "Licences"
    notices.mkdir()
    shutil.copyfile(ROOT / "COPYING", notices / "COPYING")
    for directory in ("lib/rt64", "lib/rt64/src/contrib/*", "lib/rt64/src/contrib/plume/contrib/metal-cpp",
                      "lib/RecompFrontend/lib/*", "lib/RecompFrontend/recompui/lib/*",
                      "lib/RecompFrontend/recompui/lib/lunasvg/plutovg",
                      "lib/N64ModernRuntime/thirdparty/*", "lib/N64ModernRuntime/N64Recomp"):
        for dep in ROOT.glob(directory):
            for licence in dep.glob("LICENSE*"):
                if licence.is_file():
                    shutil.copyfile(licence, notices / (dep.name + "-" + licence.name))
    for licence in args.notice:
        shutil.copyfile(licence, notices / licence.name)
    for file in resources.rglob("*"):
        if file.is_symlink() or file.suffix.lower() in {".z64", ".v64", ".n64", ".so", ".dylib", ".exe", ".zip", ".dll", ".c", ".cpp"}:
            raise ValueError(f"Unexpected resource {file}")
        if file.is_file():
            file.chmod(0o644)
    if args.rcodesign:
        subprocess.run([args.rcodesign, "sign", app], check=True)
        from verify import verify_bundle
        verify_bundle(app)
    else:
        subprocess.run(["codesign", "--force", "--sign", "-", "--timestamp=none", app], check=True)
        subprocess.run(["codesign", "--verify", "--strict", app], check=True)
    return app


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("binary", type=Path)
    p.add_argument("--art", type=Path, help="Private Test 12.6 assets/megamix directory")
    p.add_argument("--notice", type=Path, action="append", default=[])
    p.add_argument("--rcodesign", type=Path, help="Use apple-codesign on a non-Mac host")
    p.add_argument("--output", type=Path, default=Path(ARCHIVE))
    args = p.parse_args()
    if args.art and not args.art.is_dir():
        p.error("Artwork directory missing")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.output.parent) as tmp:
        base = Path(tmp) / "bundle"
        prepare(args, base)
        archive = Path(tmp) / ARCHIVE
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED, compresslevel=7) as z:
            for file in sorted(base.rglob("*")):
                if file.is_file():
                    z.write(file, file.relative_to(base))
        with zipfile.ZipFile(archive) as z:
            if z.testzip() or not (z.getinfo(NAME + ".app/Contents/MacOS/" + NAME).external_attr >> 16) & 0o111:
                raise RuntimeError("Invalid archive or missing execute bits")
        archive.replace(args.output)


if __name__ == "__main__":
    main()
