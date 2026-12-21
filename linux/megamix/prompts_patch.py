"""Resolve Rev 1 button tiles at the native string rasterizer."""
from pathlib import Path
import sys


def patch(directory):
    file = directory / "funcs_3.c"
    src = file.read_text()
    entry = "RECOMP_FUNC void func_80008D50(uint8_t* rdram, recomp_context* ctx) {"
    replacement = entry + """
    extern uint32_t nm_prompt(uint8_t*, unsigned);
    uint32_t tile = nm_prompt(rdram, (uint32_t)ctx->r4);
    if (tile) { ctx->r2 = S32(tile); return; }"""
    if src.count(entry) != 1:
        raise ValueError("Missing US Rev 1 button tile lookup")
    if replacement not in src:
        file.write_text(src.replace(entry, replacement))

    # The arena tabs and stable arrows are textures. The move diagrams use
    # separate CI4 sprites. Both are expanded by the same Rev 1 loader.
    file = directory / "funcs_1.c"
    src = file.read_text()
    if "nm_prompt_sprite(" in src:
        return
    entry = "RECOMP_FUNC void func_80003C94(uint8_t* rdram, recomp_context* ctx) {"
    loaded = "L_80003D28:\n"
    if src.count(entry) != 1 or src.count(loaded) != 1:
        raise ValueError("Missing Rev 1 sprite loader")
    src = src.replace(entry, entry + "\n    const unsigned prompt_file = (uint16_t)ctx->r5;")
    src = src.replace(loaded, loaded + """    if ((prompt_file >= 0x45ac && prompt_file <= 0x45ad) ||
        (prompt_file >= 0x49e4 && prompt_file <= 0x49f4)) {
        extern void nm_prompt_sprite(uint8_t*, unsigned, uint32_t, unsigned);
        nm_prompt_sprite(rdram, prompt_file, (uint32_t)ctx->r17, MEM_W(0x18,ctx->r29));
    }
""")
    file.write_text(src)


if __name__ == "__main__":
    patch(Path(sys.argv[1]))
