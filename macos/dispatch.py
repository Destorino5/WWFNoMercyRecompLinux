"""Generate Apple Silicon game units with data-driven mod dispatch."""
import re
import sys
from pathlib import Path

ENTRY = re.compile(r"^RECOMP_FUNC void (\w+)\(uint8_t\* rdram, recomp_context\* ctx\) \{", re.M)


def write_changed(path, data):
    if not path.exists() or path.read_text() != data:
        path.write_text(data)


def generate(source, overrides, output, units):
    output.mkdir(parents=True, exist_ok=True)
    slots = {}

    def instrument(match):
        name = match.group(1)
        if name in slots:
            raise ValueError(f"Multiple definitions of {name}")
        slots[name] = len(slots)
        return f"{match[0]}\n    NM_MAC_DISPATCH({slots[name]});"

    sources = sorted(source.glob("*.c"))
    if set(units) - {path.name for path in sources}:
        raise ValueError("Unexpected Megamix source unit")
    for path in sources:
        if path.name in units:
            path = overrides / path.name
        text = path.read_text()
        patched, count = ENTRY.subn(instrument, text)
        if count != len(re.findall(r"^\s*RECOMP_FUNC\b", text, re.M)):
            raise ValueError(f"Unrecognised game function signature in {path}")
        write_changed(output / path.name, '#include "mac_dispatch.h"\n' + patched)
    if not slots:
        raise ValueError("No recompiled game functions found")
    write_changed(output / "mac_functions.inc", "".join(f"    {name},\n" for name in slots))
    print(f"Mac mod dispatch covers {len(slots)} game functions in {len(sources)} units")


if __name__ == "__main__":
    generate(*map(Path, sys.argv[1:4]), set(sys.argv[4:]))
