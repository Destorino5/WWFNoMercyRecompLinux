"""Start an optional Exhibition from its game-owned setup, outside mod hook targets."""
from pathlib import Path
import sys

# 80108F08 is the menu dispatcher call. 8011284C is the corresponding
# match launch in the stock dispatcher's epilogue. A custom card has no
# player-select screen to persist, so it omits that screen's cursor save.
CARDS = {
    45: ("80106AB0", """    extern void nm_megamix_intro(uint8_t*);
    nm_megamix_intro(rdram);
    func_80106AB0(rdram, ctx);"""),
    50: ("80111158", """    extern int nm_megamix_card(uint8_t*, const recomp_context*);
    if (nm_megamix_card(rdram, ctx)) {
        func_80135EE8(rdram, ctx);
        MEM_B(S32(0x800BD5A0), 0) = 0;
        MEM_B(S32(0x800A10F1), 0) = 0;
        for (int32_t i = 0; i < 4; ++i) MEM_W(S32(0x801064B0), 4*i) = -1;
        MEM_W(S32(0x800A872C), 0) = 1;
        ctx->r4 = 0;
        func_80136CC8(rdram, ctx);
        func_800E2CAC(rdram, ctx);
        MEM_W(S32(0x8009ED18), 0) = 0;
    } else {
        extern void nm_megamix_after_menu(uint8_t*);
        func_80111158(rdram, ctx);
        nm_megamix_after_menu(rdram);
    }""")
}


def patch(folder):
    # The primary name comes from the fifth argument to the plate renderer.
    # The subtitle is a separate roster lookup. Use DDP's long and short
    # match-local names without changing either of the original pointers.
    path = folder / "funcs_46.c"
    code = path.read_text()
    fields = [
        ("    // 0x80107D8C: lw          $s4, 0x50($sp)\n    ctx->r20 = MEM_W(ctx->r29, 0X50);", 20, 1),
        ("    func_8000A8E0(rdram, ctx);", 2, 0),
    ]
    for anchor, dest, short in fields:
        body = (anchor + "\n    extern uint32_t nm_megamix_entrance_name(uint32_t, int);\n"
                f"    ctx->r{dest} = S32(nm_megamix_entrance_name(ctx->r{dest}, {short}));")
        if code.count(anchor) != 1:
            raise ValueError(f"Unexpected nameplate lookup in {path}")
        if body not in code:
            code = code.replace(anchor, body)
    path.write_text(code)
    # Both the menu preview and the launch rebuild the participant block.
    # Initialise its labels at the common return, including on a rematch.
    path = folder / "funcs_59.c"
    code = path.read_text()
    anchor = "    // 0x80137024: jr          $ra"
    body = ("    extern void nm_megamix_customise(uint8_t*);\n"
            "    nm_megamix_customise(rdram);\n" + anchor)
    if code.count(anchor) != 1:
        raise ValueError("Unknown 1.1 match setup")
    if body not in code:
        path.write_text(code.replace(anchor,body))
    for unit, (target, body) in CARDS.items():
        path = folder / f"funcs_{unit}.c"
        code = path.read_text()
        if code.count(body) == 1:
            continue
        anchor = f"    func_{target}(rdram, ctx);"
        if code.count(anchor) != 1 or "extern int nm_megamix_card" in code:
            raise ValueError(f"Unexpected exhibition dispatch in {path}")
        path.write_text(code.replace(anchor, body))


if __name__ == "__main__":
    patch(Path(sys.argv[1]))
