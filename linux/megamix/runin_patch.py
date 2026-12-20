"""Connect USA Rev 1 run-ins and the winner's replay to the media library."""
from pathlib import Path


def patch(folder: Path) -> None:
    # N64Recomp duplicates the music dispatch in overlapping functions.
    # Check every copy, including the branch delay slots at the return.
    edits = (
        # The native winner mask (including team and story rules) has
        # already been resolved to a live model ID and its attire here.
        (19, """    // 0x800DBB44: sra         $a1, $a1, 16
    ctx->r5 = S32(SIGNED(ctx->r5) >> 16);
    func_8000AAF4(rdram, ctx);""",
         """    // 0x800DBB44: sra         $a1, $a1, 16
    ctx->r5 = S32(SIGNED(ctx->r5) >> 16);
    {
        extern int nm_victory_theme(uint32_t, uint32_t);
        if (nm_victory_theme((uint16_t)ctx->r4, (uint16_t)ctx->r5))
            ctx->r2 = 0x16; // the game's neutral result cue at 800DBB60
        else
            func_8000AAF4(rdram, ctx);
    }""", 1),
        (30, "L_8011E2C8:\n    // 0x8011E2C8: lw          $ra, 0x7C($sp)",
         """L_8011E2C8:
    {
        extern int nm_flat_aisle(const uint8_t*);
        if (nm_flat_aisle(rdram)) ctx->f0.u32l = 0;
    }
    // 0x8011E2C8: lw          $ra, 0x7C($sp)""", 1),
        (20, "RECOMP_FUNC void func_800E22D8(uint8_t* rdram, recomp_context* ctx) {",
         """RECOMP_FUNC void func_800E22D8(uint8_t* rdram, recomp_context* ctx) {
    extern void nm_runin_theme(uint32_t, uint32_t);
    if ((int16_t)ctx->r4 >= 0) nm_runin_theme((uint16_t)ctx->r4, (uint16_t)ctx->r5);""", 1),
        (18, """    // 0x800DA148: sh          $v0, 0x1EDA($at)
    MEM_H(0X1EDA, ctx->r1) = ctx->r2;""",
         """    // 0x800DA148: sh          $v0, 0x1EDA($at)
    MEM_H(0X1EDA, ctx->r1) = ctx->r2;
    {
        extern void nm_runin_end(void);
        nm_runin_end();
    }""", 2),
        (20, "RECOMP_FUNC void func_800E2110(uint8_t* rdram, recomp_context* ctx) {",
         """RECOMP_FUNC void func_800E2110(uint8_t* rdram, recomp_context* ctx) {
    extern void nm_runin_end(void);
    nm_runin_end();""", 1),
    )
    for unit, anchor, replacement, copies in edits:
        path = folder / f"funcs_{unit}.c"
        text = path.read_text()
        if text.count(replacement) == copies:
            continue
        if replacement in text or text.count(anchor) != copies:
            raise ValueError(f"Unexpected run-in instruction in {path}: {anchor}")
        path.write_text(text.replace(anchor, replacement))


if __name__ == "__main__":
    import sys
    patch(Path(sys.argv[1]))
