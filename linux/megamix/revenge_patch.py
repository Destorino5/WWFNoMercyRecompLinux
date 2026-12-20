#!/usr/bin/env python3
"""Attach DDP graphics and move hooks to generated No Mercy USA Rev 1 C."""
from pathlib import Path
import sys


def patch(directory):
    draw = '    func_800028B4(rdram, ctx);'
    select = """    // 0x8013CF04: lh          $a3, 0x0($v1)
    ctx->r7 = MEM_H(ctx->r3, 0X0);"""
    done = '    // 0x8013D5FC: lw          $ra, 0x5C($sp)'
    hooks = [
        (1, draw, 'nm_ddp_draw_', f"""    extern void nm_ddp_draw_begin(uint8_t*, uint32_t);
    extern void nm_ddp_draw_end(uint8_t*);
    nm_ddp_draw_begin(rdram, ctx->r5);
{draw}
    nm_ddp_draw_end(rdram);"""),
        (36, select, 'nm_ddp_move', f"""{select}
    extern uint32_t nm_ddp_move(const uint8_t*, uint32_t, uint32_t, uint32_t);
    ctx->r7 = nm_ddp_move(rdram, ctx->r18, ctx->r2, ctx->r7);"""),
        (36, done, 'nm_ddp_check_moves', f"""    {{
        extern void nm_ddp_check_moves(const uint8_t*, uint32_t);
        nm_ddp_check_moves(rdram, ctx->r18);
    }}
{done}""")
    ]
    edits = {}
    for unit, original, symbol, wrapped in hooks:
        source = directory / f'funcs_{unit}.c'
        code = edits[source] if source in edits else source.read_text()
        if code.count(original) != 1:
            raise SystemExit(f'{source}: unexpected {symbol} insertion site count')
        if wrapped in code:
            continue
        if symbol in code:
            raise SystemExit(f'{source}: unrecognized {symbol} hook')
        edits[source] = code.replace(original, wrapped)
    for path, code in edits.items():
        path.write_text(code)


if __name__ == '__main__':
    patch(Path(sys.argv[1]))
