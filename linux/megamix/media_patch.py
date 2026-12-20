"""Install the USA Rev 1 entrance music filter in generated Linux sources."""
import re
import sys
from pathlib import Path


def install(folder: Path) -> None:
    target = b'RECOMP_FUNC void func_80028888('
    declaration = b'extern int nm_media_music_voice(const uint8_t*, uint32_t);'
    insertion = b'    if (nm_media_music_voice(rdram, (uint32_t)ctx->r16)) ctx->r3 = 0;'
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
