"""Observe the Rev 1 entrance ignition and filter superseded stage submissions."""
from pathlib import Path
import sys


def patch(folder: Path) -> None:
    changes = {}
    for unit, calls in (
        (47, (("8010BAC8", "8011DC30", 0),)),
        (49, (("8011C420", "8011C274", 4),
              ("8011C628", "8011B6A8", 4),
              ("8011C858", "8011B6A8", 7),
              ("8011C4CC", "8011C274", 3),
              ("8011C810", "8011C274", 7),
              ("8011CB08", "8011C274", 11))),
    ):
        path = folder / f"funcs_{unit}.c"
        code = original = path.read_text()
        include = '#include "megamix/cue.h"\n'
        if include not in code:
            code = include + code
        for address, target, effect in calls:
            marker = f"    // 0x{address}: jal         0x{target}\n"
            if code.count(marker) != 1:
                raise ValueError(f"{path}: unexpected call at {address}")
            start = code.index(marker)
            end = code.index("        goto after_", start)
            call = f"func_{target}(rdram, ctx);\n"
            hooked = (f"    if (!nm_cue_replaces_sprite({effect})) " + call if effect
                      else "    nm_cue_stage_group(rdram, ctx);\n    " + call)
            if code[start:end].endswith(hooked):
                continue
            if end - start > 256 or not code[start:end].endswith("    " + call):
                raise ValueError(f"{path}: unexpected instruction sequence at {address}")
            code = code[:end - len(call) - 4] + hooked + code[end:]
        if unit == 49:
            marker = "    // 0x8011E0D4: lui         $a1, 0x8010"
            if code.count(marker) != 1:
                raise ValueError("Unexpected entrance lighting pass")
            update = "    nm_cue_house_lights(rdram);\n"+marker
            if update not in code:
                code = code.replace(marker,update)
        if code != original:
            changes[path] = code
    for path, code in changes.items():
        path.write_text(code)


if __name__ == "__main__":
    patch(Path(sys.argv[1]))
