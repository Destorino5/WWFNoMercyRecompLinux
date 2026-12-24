"""Exercise game hook dispatch with the same headers and compiler as the port. No ROM needed."""
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import unittest

from dispatch import generate

MAC = Path(__file__).resolve().parent
INCLUDE = MAC.parent / "lib/N64ModernRuntime/N64Recomp/include"


class DispatchTests(unittest.TestCase):
    def test_calls_and_reset(self):
        with TemporaryDirectory() as temp:
            work = Path(temp)
            clean, megamix, out = (work / name for name in ("clean", "megamix", "out"))
            clean.mkdir()
            megamix.mkdir()
            (clean / "funcs.h").write_text("""
#include "recomp.h"
void guest(uint8_t* rdram, recomp_context* ctx);
void caller(uint8_t* rdram, recomp_context* ctx);
""")
            source = """#include "funcs.h"
RECOMP_FUNC void guest(uint8_t* rdram, recomp_context* ctx) {
    rdram[0] = 1;
}
RECOMP_FUNC void caller(uint8_t* rdram, recomp_context* ctx) {
    guest(rdram, ctx);
}
"""
            (clean / "a.c").write_text(source)
            (megamix / "a.c").write_text(source.replace("= 1;", "= 2;"))
            generate(clean, megamix, out, {"a.c"})
            self.assertEqual((clean / "a.c").read_text(), source)
            (work / "run.c").write_text("""
#include <assert.h>
#include "mac_dispatch.h"
#include "funcs.h"

static void replacement(uint8_t* rdram, recomp_context* ctx) {
    rdram[0] = ctx->r4;
}

int main(void) {
    uint8_t ram[1] = {0};
    recomp_context ctx = {0};
    ctx.r4 = 3;
    recomp_func_t* volatile indirect = guest;
    caller(ram, &ctx);
    assert(ram[0] == 2);
    assert(!nm_mac_redirect(guest, NULL));
    assert(!nm_mac_redirect(guest, guest));
    assert(!nm_mac_redirect(replacement, guest));
    assert(nm_mac_redirect(guest, replacement));
    caller(ram, &ctx);
    assert(ram[0] == 3);
    ctx.r4 = 4;
    indirect(ram, &ctx);
    assert(ram[0] == 4);
    nm_mac_clear_redirects();
    indirect(ram, &ctx);
    assert(ram[0] == 2);
    assert(nm_mac_redirect(caller, replacement));
    caller(ram, &ctx);
    assert(ram[0] == 4);
    nm_mac_clear_redirects();
    caller(ram, &ctx);
    assert(ram[0] == 2);
}
""")
            exe = work / "test"
            subprocess.run([os.environ.get("CC", "clang"), "-std=c11", "-O2",
                            "-I", INCLUDE, "-I", clean, "-I", out, "-I", MAC,
                            MAC / "dispatch.c", out / "a.c", work / "run.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_rejects_unrecognised_signatures(self):
        with TemporaryDirectory() as temp:
            work = Path(temp)
            (work / "bad.c").write_text("RECOMP_FUNC void guest(void) {}\n")
            with self.assertRaisesRegex(ValueError, "signature"):
                generate(work, work, work / "out", set())


if __name__ == "__main__":
    unittest.main()
