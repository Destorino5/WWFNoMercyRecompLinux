"""Install the USA Rev 1 entrance music filter in generated Linux sources."""
import re
import sys
from pathlib import Path


def install(folder: Path) -> None:
    # Allow the imported theme through the same fade and busy checks
    # as all stock requests, including the silent victory placeholder.
    dispatch = folder / 'funcs_8.c'
    text = dispatch.read_text()
    for pc, insn, extra in (
        ("800180D4", "ctx->r2 = MEM_H(ctx->r16, 0X0);",
         """    {
        extern int nm_revenge_request(unsigned);
        if (nm_revenge_request((uint16_t)ctx->r22)) ctx->r2 = 0;
    }"""),
        ("8001810C", "ctx->r4 = MEM_H(ctx->r16, 0X0);",
         """    {
        extern int nm_revenge_play(uint8_t*,recomp_context*,unsigned);
        if (nm_revenge_play(rdram,ctx,(uint16_t)ctx->r22)) goto L_800181CC;
    }"""),
    ):
        start = text.index(f"    // 0x{pc}:")
        pos = text.index(insn, start)+len(insn)
        if pos-start>115 or "L_800181CC:" not in text:
            raise ValueError("Unexpected Rev 1 music dispatcher")
        if not text.startswith("\n"+extra,pos):
            text=text[:pos]+"\n"+extra+text[pos:]
    dispatch.write_text(text)
    target = b'RECOMP_FUNC void func_80028888('
    declaration = b'extern int nm_media_voice_volume(const uint8_t*, uint32_t, int);'
    insertion = b'    ctx->r3 = S32(nm_media_voice_volume(rdram, (uint32_t)ctx->r16, (int)ctx->r3));'
    candidates = [path for path in folder.glob('funcs_*.c') if target in path.read_bytes()]
    if len(candidates) != 1:
        raise RuntimeError('Expected one Rev 1 music mixer at 0x80028888')
    path = candidates[0]
    source = path.read_bytes()
    newline = b'\r\n' if b'\r\n' in source else b'\n'
    code = source[source.index(target):].split(b'\nRECOMP_FUNC ', 1)[0]
    anchor = re.findall(rb'    // 0x800288BC: lh\s+\$v1, 0x9E\(\$s0\)\r?\n'
                        rb'    ctx->r3 = MEM_H\(ctx->r16, 0X9E\);\r?\n', code)
    if len(anchor) != 1 or source.count(anchor[0]) != 1:
        raise RuntimeError('Rev 1 voice volume instruction changed')
    if declaration in source or insertion in source:
        if source.count(declaration) != 1 or source.count(insertion) != 1 or anchor[0] + insertion not in code:
            raise RuntimeError('Partial or duplicate music filter hook')
        return
    source = source.replace(target, declaration + newline + target)
    path.write_bytes(source.replace(anchor[0], anchor[0] + insertion + newline))


if __name__ == '__main__':
    install(Path(sys.argv[1]))
