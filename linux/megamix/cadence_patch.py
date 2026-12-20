"""Sample the solo entrance just before its US Rev 1 task handoff."""
from pathlib import Path
import sys


def apply(directory):
    path = directory / "funcs_37.c"
    src = path.read_text()
    marker = "    // 0x800DA680: jal         0x80003050\n"
    call = "    func_80003050(rdram, ctx);\n"
    before = "    nm_draw_entrance_half_tick(rdram, ctx);\n"
    if src.count(marker) != 1 or src.count(call) != 1:
        raise ValueError(f"{path}: unrecognised entrance handoff")
    context = src[src.index(marker):src.index(call)]
    if len(context) > 240 or "ctx->r4 = ADD32(ctx->r4, ctx->r2);" not in context:
        raise ValueError(f"{path}: unexpected entrance task")
    if context.endswith(before):
        return
    header = '#include "native60.h"\n'
    if header not in src:
        src = header + src
    path.write_text(src.replace(call, before + call))


if __name__ == "__main__":
    apply(Path(sys.argv[1]))
