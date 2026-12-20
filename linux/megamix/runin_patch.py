"""Connect the USA Rev 1 mid-match entrant to the venue and music systems."""
from pathlib import Path


def patch(folder: Path) -> None:
    # N64Recomp duplicates the music dispatch in overlapping functions.
    # Check every copy, including the branch delay slots at the return.
    edits = (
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
        # The strike dispatcher has resolved contact and passed the
        # evade branch. s2 is the attacker and s1 the struck actor.
        (30,"L_80121924:", """L_80121924:
    {
        extern void nm_rumble_strike(uint8_t*, uint32_t, uint32_t);
        nm_rumble_strike(rdram, ctx->r18, ctx->r17);
    }""",1),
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
