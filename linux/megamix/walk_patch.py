"""Attach the entrance and motion hooks to a generated US Rev 1 build."""
from pathlib import Path
import sys


HOOKS = {
    6: {
        "80011A54": "if (nm_motion_header(ctx, 0)) return;",
        "80011A78": "if (nm_motion_header(ctx, 1)) return;",
        "80011AC0": "if (nm_motion_header(ctx, 2)) return;",
        "80011AE8": "if (nm_motion_status(rdram, ctx)) return;",
        # Private donor motions have no stock action/sound records. A
        # missing record is handled explicitly by the caller at 800138B8.
        "80011BD8": "if (nm_motion_private(ctx->r5)) { nm_motion_descriptor(rdram,ctx); return; }",
    },
    7: {
        "80011D30": "if (nm_motion_private(ctx->r4)) { ctx->r2 = S32(nm_finisher_events(rdram,ctx->r4)); return; }",
        # Championship and preview actors can also restart a motion at
        # a specified frame, without going through the sequential loader.
        "80012994": "if (nm_motion_seek(rdram, ctx)) return;",
        "80012A8C": "if (nm_motion_frame(rdram, ctx, 1)) return;",
        "80012B24": "if (nm_motion_frame(rdram, ctx, 0)) return;",
    },
    10: {},
    37: {
        "800DA568": "nm_walk_draw(rdram);",
        "800DA710": "nm_walk_stop(rdram, ctx);",
    },
    42: {"800E609C": "if (nm_motion_resolve(rdram, ctx)) return;"},
    45: {"801075DC": "nm_walk_title(rdram);"},
    47: {"8010B778": "nm_walk_begin(rdram, ctx);"},
}


def apply(directory):
    edits = {}
    for unit, funcs in HOOKS.items():
        path = directory / f"funcs_{unit}.c"
        src = original = path.read_text()
        inc = '#include "megamix/walk.h"\n'
        if inc not in src:
            src = inc + src
        for name, hook in funcs.items():
            start = f"RECOMP_FUNC void func_{name}(uint8_t* rdram, recomp_context* ctx) {{"
            if src.count(start) != 1:
                raise ValueError(f"{path}: expected one function {name}")
            index = src.index(start) + len(start)
            mark = "\n    " + hook
            if not src.startswith(mark, index):
                src = src[:index] + mark + src[index:]
        if unit == 7:
            # Apply once at 80012550. The half-frame solver uses the two
            # finished samples and must not rotate either of them again.
            call = "    func_80012BE0(rdram, ctx);\n"
            before = "    nm_walk_gaze(rdram, (uint32_t)ctx->r4);\n" + call
            if src.count(call) != 1:
                raise ValueError(f"{path}: unexpected joint solver call")
            if before not in src:
                src = src.replace(call, before)
            # Change the visual root only after the leg solver has
            # finished writing its displacement to the stage actor.
            call = "    // 0x8001275C: lw          $a1, 0xE4($sp)\n"
            before = ("    nm_walk_stage_root(rdram, (unsigned)ctx->r22 & 0x7fffff, "
                      "((unsigned)ctx->r1 + 0x113c) & 0x7fffff, "
                      "((unsigned)ctx->r29 + 0xe4) & 0x7fffff);\n" + call)
            if src.count(call) != 1:
                raise ValueError(f"{path}: unexpected root transform")
            if before not in src:
                src = src.replace(call, before)
        if unit == 47:
            # The recompiler also emits the shared tail as a second entry.
            call = "    ctx->r6 = MEM_B(ctx->r17, 0X2A9);\n    // 0x801101B8:"
            hook = ("    { extern int nm_entrance_prop(const unsigned char*, unsigned, int);\n"
                    "      ctx->r6 = S32(nm_entrance_prop(rdram, MEM_HU(ctx->r17, 0X264), "
                    "MEM_B(ctx->r17, 0X2A9))); }\n    // 0x801101B8:")
            if src.count(call)+src.count(hook)!=2:
                raise ValueError("Unexpected entrance prop loader")
            src=src.replace(call,hook)
        if unit == 10:
            call = "    func_80021B10(rdram, ctx);\n"
            after = call + "    nm_walk_rope_built(rdram, (unsigned)ctx->r18-1u);\n"
            if src.count(call)!=1:
                raise ValueError("Unexpected native rope rebuild")
            if after not in src:
                src=src.replace(call,after)
        if unit == 37:
            # Camera solved, before 800DA5A4 visits the title nodes.
            call = "    func_800E2388(rdram, ctx);\n"
            after = call + "    nm_walk_camera(rdram);\n"
            if src.count(call) != 1:
                raise ValueError(f"{path}: unexpected entrance camera call")
            if after not in src:
                src = src.replace(call, after)
        if unit == 47:
            # The story dispatcher temporarily borrows the regular entrance
            # driver. Release it before the next camera and cast are read.
            label = "L_8010E9C0:\n"
            call = "    // 0x8010E9C0: jal         0x8010D29C\n"
            end = label + "    nm_walk_stop(rdram, ctx);\n" + call
            if end not in src:
                if src.count(label + call) != 1:
                    raise ValueError(f"{path}: unexpected Championship scene handoff")
                src = src.replace(label + call, end)
        if src != original:
            edits[path] = src
    for path, src in edits.items():
        path.write_text(src)


if __name__ == "__main__":
    apply(Path(sys.argv[1]))
