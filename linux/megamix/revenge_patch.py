#!/usr/bin/env python3
"""Attach DDP graphics and move hooks to generated No Mercy USA Rev 1 C."""
from pathlib import Path
import sys


def patch(directory):
    draw = '    func_800028B4(rdram, ctx);'
    select = """    // 0x8013CF04: lh          $a3, 0x0($v1)
    ctx->r7 = MEM_H(ctx->r3, 0X0);"""
    done = '    // 0x8013D5FC: lw          $ra, 0x5C($sp)'
    culled = """    // 0x8000266C: beql        $v0, $zero, L_800026EC
    if (ctx->r2 == 0) {"""
    live = "    // 0x800EC71C: sh          $v0, 0x30A($a3)"
    lookup = "    // 0x80130878: lh          $v0, 0x30A($a0)"
    # The opening match state has already built all four actors and
    # reserved stage furniture. Go through the game's pickup path, once.
    opening = '    // 0x801148B4: lui         $v0, 0x8016'
    pickup = '    // 0x801407D4: andi        $v0, $s5, 0x4'
    hooks = [
        (29, opening, 'nm_opening_weapon', """    {
        extern int nm_opening_weapon(const uint8_t *, unsigned);
        extern void func_80140694(uint8_t *, recomp_context *);
        for (unsigned seat=0; seat<4; ++seat) {
            int item=nm_opening_weapon(rdram,seat);
            if (item<0) continue;
            recomp_context take=*ctx;
            take.r4=S32(0x80159990u+seat*0x358);
            take.r5=0x10002; // explicit item, set both held and visible IDs
            take.r6=item;
            func_80140694(rdram,&take);
        }
    }
""" + opening),
        (36, pickup, 'nm_explicit_weapon', """    // nm_explicit_weapon uses a private mode only at match opening.
    if (ctx->r21 == 0x10002) {
        ctx->r16=ctx->r6;
        goto L_801408EC;
    }
""" + pickup),
        (22, live, 'nm_finisher_action', f"""    extern uint32_t nm_finisher_action(unsigned, unsigned, unsigned);
    ctx->r2 = nm_finisher_action((uint32_t)ctx->r5, (uint32_t)ctx->r6, (uint16_t)ctx->r2);
{live}"""),
        (34, lookup, 'nm_finisher_track', f"""    {{
        extern uint32_t nm_finisher_track(unsigned, unsigned);
        uint32_t track = nm_finisher_track((uint16_t)MEM_H(ctx->r4, 0X30A), (uint32_t)ctx->r5);
        if (track) {{ ctx->r2 = track; return; }}
    }}
{lookup}"""),
        (1, culled, 'nm_ddp_joint_needed', culled + """
        extern int nm_ddp_joint_needed(uint32_t);
        uint32_t actor = MEM_W(ctx->r16, 4);
        if (nm_ddp_joint_needed(actor)) {
            recomp_context joint = *ctx;
            joint.r4 = S32(actor + 0x9c);
            joint.r5 = ADD32(ctx->r16, ctx->r20);
            func_80038880(rdram, &joint);
        }"""),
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
