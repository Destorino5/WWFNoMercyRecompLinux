"""Package the game and redistributable files, never the build or config trees."""

import hashlib
from pathlib import Path
import shutil
import subprocess
import tarfile
import tempfile

CRT_SHA256 = "aa26136a93d307e42cb4c11471f74cd0277abec780063701123581d2847ef66c"
NAME = "NoMercyRecompiled-Linux"


def copy_tracked(repo, folder, dest):
    files = subprocess.check_output(["git", "ls-files", "-z", "--", folder], cwd=repo)
    if not files:
        raise ValueError("No tracked assets in " + str(repo / folder))
    for name in files.decode().rstrip("\0").split("\0"):
        src = repo / name
        if src.is_symlink() or src.suffix.lower() in {".z64", ".n64", ".v64", ".zip", ".sav", ".srm"}:
            raise ValueError("Unexpected file in assets: " + name)
        target = dest / Path(name).relative_to(folder)
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(src, target)


def bundle_crt(archive, stage):
    # Extract only the library and notices from this exact x86_64 package.
    if hashlib.sha256(archive.read_bytes()).hexdigest() != CRT_SHA256:
        raise ValueError("Unexpected librashader package. Check linux/README.md for the pinned build.")
    for member, dest in (
        ("usr/lib/librashader.so.0.12.1", "lib/librashader.so"),
        ("usr/share/licenses/librashader/LICENSE.md", "licenses/librashader/LICENSE.md"),
        ("usr/share/licenses/librashader/LICENSE-GPL.md", "licenses/librashader/LICENSE-GPL.md"),
    ):
        target = stage / dest
        target.parent.mkdir(parents=True, exist_ok=True)
        with target.open("wb") as out:
            subprocess.run(["tar", "--zstd", "-xOf", archive, member], stdout=out, check=True)


def package(root, build, crt_package=None):
    output = build / (NAME + "-x86_64.tar.gz")
    with tempfile.TemporaryDirectory(dir=build) as tmp:
        stage = Path(tmp) / NAME
        stage.mkdir()
        exe = stage / "NoMercyRecompiled"
        shutil.copyfile(build / exe.name, exe)
        exe.chmod(0o755)
        if shutil.which("strip"):
            subprocess.run(["strip", "--strip-unneeded", exe], check=True)
        for name in ("COPYING", "CONTRIBUTING.md", "recompcontrollerdb.txt", "linux/megamix/media_import.py"):
            shutil.copyfile(root / name, stage / Path(name).name)
        readme = (root / "linux/README.md").read_text()
        (stage / "README.md").write_text(readme.replace("](../docs/", "](docs/"))
        # Keep links between the playtest guide and technical notes usable offline.
        guides = subprocess.check_output(
            ["git", "ls-files", "--", "docs/megamix-test-*.md"], cwd=root, text=True).splitlines()
        for name in (*guides, "docs/aki-megamix-roadmap.md",
                     "linux/megamix/walk.md", "linux/megamix/media.md", "linux/megamix/pyro.md",
                     "linux/megamix/revenge.md", "linux/megamix/nitro.md", "linux/megamix/hud.md"):
            (stage / name).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(root / name, stage / name)
        copy_tracked(root, "assets", stage / "assets")
        copy_tracked(root / "lib/rt64", "src/contrib/crt", stage / "crt")
        for directory in ("lib/N64ModernRuntime", "lib/RecompFrontend", "lib/rt64", "src/ra/rcheevos"):
            paths = subprocess.check_output(
                ["git", "ls-files", "--recurse-submodules", "-z", "--", directory], cwd=root)
            for name in paths.decode().rstrip("\0").split("\0"):
                path = Path(name)
                if path.stem.upper() in ("LICENSE", "COPYING", "LICENSE-MIT", "LICENSE-APACHE"):
                    target = stage / "licenses" / path
                    target.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copyfile(root / path, target)
        if crt_package:
            bundle_crt(crt_package, stage)
        archive = Path(tmp) / output.name
        with tarfile.open(archive, "w:gz", format=tarfile.GNU_FORMAT) as tar:
            tar.add(stage, arcname=NAME)
        archive.replace(output)
    print("Linux package:", output)
    return output
