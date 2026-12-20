"""Tag intermediate US Rev 1 lists and sample the solo entrance at task handoff."""
from pathlib import Path
import sys


def apply(directory):
    # 80003014..80003018 computes a2 = (end index >= draw count) for this task.
    # Tag only its intermediate lists. Keep each original sync and end.
    worker = directory / "funcs_1.c"
    source = worker.read_text()
    boundary = "    // 0x80002E2C: sw          $zero, 0x4($a1)\n"
    store = "    MEM_W(0X4, ctx->r5) = "
    hook = "nm_layer_sync(ctx->r4, ctx->r6);"
    final = ("    // 0x80003014: slt         $a2, $s0, $a2\n"
             "    ctx->r6 = SIGNED(ctx->r16) < SIGNED(ctx->r6) ? 1 : 0;\n"
             "    // 0x80003018: xori        $a2, $a2, 0x1\n"
             "    ctx->r6 = ctx->r6 ^ 0X1;\n")
    if source.count(final) != 1 or source.count("    func_80002DE4(rdram, ctx);") != 1:
        raise ValueError("Unrecognised US Rev 1 final display list test")
    if boundary + store + hook not in source:
        if source.count(boundary + store + "0;") != 1:
            raise ValueError("Missing US Rev 1 display list boundary")
        worker.write_text(source.replace(boundary + store + "0;", boundary + store + hook))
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
