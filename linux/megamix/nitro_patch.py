"""Wire the additional venue's file IDs into USA Rev 1 generated functions."""
from pathlib import Path
import sys

# The file table rejects all ordinary IDs beyond 0x4C02. Check only our own
# private interval before entering its original bounds check.
def file_hook(destination):
    return f"""    extern int nm_nitro_file(uint8_t*, uint32_t, uint32_t, uint32_t);
    extern int nm_roster_file(uint8_t*, uint32_t, uint32_t, uint32_t);
    if (((uint16_t)ctx->r5 >= 0x7100u && (uint16_t)ctx->r5 < 0x7120u) &&
        nm_roster_file(rdram, (uint32_t)ctx->r4, (uint16_t)ctx->r5, {destination})) {{
        ctx->r2 = ctx->r4;
        return;
    }}
    if ((uint32_t)ctx->r5 >= 0x7000u && (uint32_t)ctx->r5 < 0x7300u &&
        nm_nitro_file(rdram, (uint32_t)ctx->r4, (uint16_t)ctx->r5, {destination})) {{
        ctx->r2 = ctx->r4;
        return;
    }}"""


HOOKS = {
    '80003BD0': file_hook('0u'),
    '80003C94': file_hook('(uint32_t)ctx->r6'),
    '80010314': """    extern uint32_t nm_nitro_list(uint8_t*, uint32_t, uint32_t, uint32_t);
    uint32_t nitro_list = nm_nitro_list(rdram, (uint32_t)ctx->r5, (uint32_t)ctx->r6, (uint16_t)ctx->r7);
    if (nitro_list) {
        ctx->r5 = (int32_t)nitro_list;
        ctx->r6 = (int32_t)(nitro_list + 0x100u);
    }""",
    '8000C8CC': """    extern uint32_t nm_nitro_material(uint8_t*, uint32_t, uint32_t);
    uint32_t nitro_pal = nm_nitro_material(rdram, (uint16_t)ctx->r5, (uint16_t)ctx->r6);
    if (nitro_pal) {
        ctx->r5 = nitro_pal + 1u;
        ctx->r6 = nitro_pal;
    }""",
    '80021B10': """    extern void nm_nitro_ropes(uint8_t*, uint32_t, uint32_t);
    nm_nitro_ropes(rdram, (uint32_t)ctx->r4, (uint32_t)ctx->r5);""",
    '8011D05C_ovl_b': """    extern uint32_t nm_nitro_emitter_height(uint32_t, uint32_t);
    ctx->r2 = nm_nitro_emitter_height((uint32_t)ctx->r21, (uint32_t)ctx->r2);""",
    '80109418': """    extern uint32_t nm_nitro_lighting(const uint8_t*, uint32_t);
    ctx->r2 = S32(nm_nitro_lighting(rdram, (uint32_t)ctx->r2));""",
    '80108038': """    extern uint32_t nm_nitro_badge(uint8_t*, uint32_t, uint32_t);
    ctx->r2 = S32(nm_nitro_badge(rdram, (uint32_t)ctx->r17, (uint32_t)ctx->r2));""",
}


# Adjust a temporary value after one specific lookup. Never edit shared
# event artwork, wrestler profiles or emitter tables.
AFTER = {
    '80108038': ('80108158: jal', b'    func_800DF3BC(rdram, ctx);'),
    '80109418': ('80109450: jal', b'    func_8000AB64(rdram, ctx);'),
    '8011D05C_ovl_b': ('8011D1C8: lhu', b'    ctx->r2 = MEM_HU(ctx->r20, -0X4);'),
}


def install(folder: Path):
    seen = set()
    changed = {}
    for path in folder.glob('funcs_*.c'):
        original = data = path.read_bytes()
        eol = b'\r\n' if b'\r\n' in data else b'\n'
        for address, body in HOOKS.items():
            target = f'RECOMP_FUNC void func_{address}(uint8_t* rdram, recomp_context* ctx) {{'.encode()
            if target not in data:
                continue
            if address in seen or data.count(target) != 1:
                raise ValueError(f'Duplicate Nitro hook target {address}')
            seen.add(address)
            fn = data.split(target, 1)[1].split(b'\nRECOMP_FUNC ', 1)[0]
            if f'// 0x{address[:8]}:'.encode() not in fn:
                raise ValueError(f'Unexpected Rev 1 function at {address}')
            hook = eol.join(body.encode().splitlines())
            if b'nm_nitro_' in fn:
                if fn.count(hook) != 1:
                    raise ValueError(f'Stale or partial Nitro hook at {address}')
                continue
            if address in AFTER:
                site, lookup = AFTER[address]
                if fn.count(lookup) != 1 or f'// 0x{site}'.encode() not in fn:
                    raise ValueError(f'Unexpected Nitro entrance lookup at {site}')
                data = data.replace(target + fn, target + fn.replace(lookup, lookup + eol + hook))
            else:
                data = data.replace(target, target + eol + hook)
        if data != original:
            changed[path] = data
    if set(HOOKS) != seen:
        raise ValueError(f'Missing Rev 1 venue hooks: {set(HOOKS) - seen}')
    for path, data in changed.items():
        path.write_bytes(data)


if __name__ == '__main__':
    install(Path(sys.argv[1]))
