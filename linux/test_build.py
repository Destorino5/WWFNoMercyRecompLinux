"""Exercise the Linux packaging inputs without copyrighted fixtures."""

import hashlib
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import zipfile

import build
import package


class Inputs(unittest.TestCase):
    canonical = bytes.fromhex("80371240 01234567 89abcdef")

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.path = Path(tmp.name)
        params = patch.multiple(build, ROM_SIZE=len(self.canonical),
                                ROM_SHA1=hashlib.sha1(self.canonical).hexdigest())
        params.start()
        self.addCleanup(params.stop)

    def test_byte_orders(self):
        for name, data in [("test.z64", self.canonical),
                           ("test.v64", bytes.fromhex("37804012 23016745 ab89efcd")),
                           ("test.n64", bytes.fromhex("40123780 67452301 efcdab89"))]:
            with self.subTest(name=name):
                dump = self.path / name
                dump.write_bytes(data)
                self.assertEqual(build.check_rom(dump), self.canonical)
                self.assertEqual(dump.read_bytes(), data)

    def test_nested_zip(self):
        archive = self.path / "a game.ZIP"
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
            z.writestr("README", "hello")
            z.writestr("dir/game.V64", bytes.fromhex("37804012 23016745 ab89efcd"))
        self.assertEqual(build.check_rom(archive), self.canonical)
        self.assertFalse((self.path / "dir").exists())

    def test_ambiguous_zip(self):
        archive = self.path / "both.zip"
        with zipfile.ZipFile(archive, "w") as z:
            for name in ("one.z64", "two.z64"):
                z.writestr(name, self.canonical)
        with self.assertRaisesRegex(ValueError, "Expected one"):
            build.check_rom(archive)

    def test_incorrect_revision(self):
        dump = self.path / "wrong.z64"
        dump.write_bytes(self.canonical[:-1] + b"X")
        with self.assertRaisesRegex(ValueError, "Wrong ROM"):
            build.check_rom(dump)

    def test_truncated_dump(self):
        dump = self.path / "short.z64"
        dump.write_bytes(self.canonical[:4])
        with self.assertRaisesRegex(ValueError, "32 MiB"):
            build.check_rom(dump)

    def test_unverified_crt_library(self):
        archive = self.path / "unverified.tar.zst"
        archive.write_bytes(b"unverified")
        with self.assertRaisesRegex(ValueError, "Unexpected librashader"):
            package.bundle_crt(archive, self.path)
        self.assertFalse((self.path / "lib").exists())


if __name__ == "__main__":
    unittest.main()
