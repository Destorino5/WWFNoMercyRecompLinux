"""Configure a Metal source tree without writing to the renderer checkouts."""
from pathlib import Path
import subprocess
import sys
import tempfile

PATCHES = Path(__file__).resolve().parent / "patches"
FILES = {Path("CMakeLists.txt"), Path("src/contrib/plume/plume_metal.cpp"),
         Path("src/contrib/plume/plume_metal.h")}


def stage(source, output, here=Path(".")):
    directory = output / here
    if directory.is_symlink():
        raise ValueError(f"Expected a build directory, found a symlink at {directory}")
    directory.mkdir(exist_ok=True, parents=True)
    for entry in (source / here).iterdir():
        if entry.name == ".git":
            continue
        rel = here / entry.name
        dest = output / rel
        if rel in FILES:
            if dest.is_symlink():
                raise ValueError(f"Cannot patch a symlink at {dest}")
            with tempfile.TemporaryDirectory(dir=directory) as tmp:
                updated = Path(tmp) / "out"
                subprocess.run(["patch", "-s", "-f", "-F", "0", "-o", updated,
                                entry, PATCHES / (entry.name + ".patch")], check=True)
                if not dest.exists() or dest.read_bytes() != updated.read_bytes():
                    updated.replace(dest)
        elif any(rel in target.parents for target in FILES):
            stage(source, output, rel)
        elif dest.is_symlink():
            if dest.resolve() != entry.resolve():
                raise ValueError(f"Stale build tree at {dest}. Use a fresh build directory.")
        else:
            dest.symlink_to(entry, target_is_directory=entry.is_dir())


if __name__ == "__main__":
    root = Path(sys.argv[1]).resolve(strict=True)
    out = Path(sys.argv[2]).absolute()
    if root == out.resolve() or root in out.resolve().parents:
        raise ValueError("The build tree must be outside the RT64 checkout.")
    for file in FILES:
        if not (root / file).is_file():
            raise FileNotFoundError(root / file)
    stage(root, out)
