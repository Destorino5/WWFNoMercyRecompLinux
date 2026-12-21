"""Apply game hooks to build-only copies, preserving the original generated units."""
import filecmp
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def update(dst, data):
    if not dst.exists() or dst.read_bytes() != data:
        dst.write_bytes(data)


def build(src, dst):
    dst.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(dir=dst) as stage:
        stage = Path(stage)
        for unit in src.glob("funcs_*.c"):
            shutil.copyfile(unit, stage/unit.name)
        for component in ("prompts", "card", "roster", "media", "nitro", "revenge", "walk", "runin", "cue", "cadence"):
            script = Path(__file__).with_name(component+"_patch.py")
            subprocess.run([sys.executable, "-B", script, stage], check=True)
        changed = []
        for unit in sorted(stage.glob("funcs_*.c")):
            if not filecmp.cmp(unit, src/unit.name, shallow=False):
                changed.append(unit.name)
                update(dst/unit.name, unit.read_bytes())
        if not changed:
            raise RuntimeError("No supported game units found")
        update(dst/"units.cmake", ("set(MEGAMIX_UNITS " + " ".join(changed) + ")\n").encode())


if __name__ == "__main__":
    build(Path(sys.argv[1]), Path(sys.argv[2]))
