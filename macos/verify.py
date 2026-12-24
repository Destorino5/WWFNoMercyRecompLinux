"""Check an ad hoc arm64 signature and all sealed app resources on the build host."""
import hashlib
from pathlib import Path
import plistlib
from struct import unpack_from


def require(value, error):
    if not value:
        raise ValueError(error)


def verify_bundle(app):
    root = app / "Contents"
    info = (root / "Info.plist").read_bytes()
    name = plistlib.loads(info)["CFBundleExecutable"]
    exe = (root / "MacOS" / name).read_bytes()
    seal = (root / "_CodeSignature/CodeResources").read_bytes()
    resources = plistlib.loads(seal)["files2"]
    pos = 32
    start = 0
    for _ in range(unpack_from("<I", exe, 16)[0]):
        cmd, size = unpack_from("<II", exe, pos)
        if cmd == 0x1d:  # LC_CODE_SIGNATURE
            start, length = unpack_from("<II", exe, pos + 8)
        pos += size
    require(start and start + length == len(exe), "Missing or truncated signature")
    magic, total, count = unpack_from(">III", exe, start)
    require(magic == 0xfade0cc0 and total <= length, "Invalid signature header")
    slots = dict(unpack_from(">II", exe, start + 12 + i * 8) for i in range(count))
    blob = start + slots[0]
    magic, size, version, flags, base, ident, special, pages, limit = unpack_from(">9I", exe, blob)
    hsize, algorithm, _, shift = unpack_from("4B", exe, blob + 36)
    require(magic == 0xfade0c02 and flags & 2 and hsize == 32 and algorithm == 2,
            "Expected an ad hoc SHA-256 CodeDirectory")
    require(exe[blob + ident:].split(b"\0", 1)[0].decode() == plistlib.loads(info)["CFBundleIdentifier"],
            "Wrong signing identifier")
    page = 1 << shift
    require(limit == start and pages == (limit + page - 1) // page and special >= 3, "Code range mismatch")

    def check_slot(number, data):
        offset = blob + base + number * hsize
        require(exe[offset:offset+hsize] == hashlib.sha256(data).digest(), f"Bad signature slot {number}")

    for i in range(pages):
        check_slot(i, exe[i * page:min(limit, (i + 1) * page)])
    check_slot(-1, info)
    check_slot(-3, seal)
    files = {str(p.relative_to(root)) for p in (root / "Resources").rglob("*") if p.is_file()}
    require(files == set(resources), "Resource list mismatch")
    for rel in files:
        digest = hashlib.sha256((root / rel).read_bytes()).digest()
        require(resources[rel]["hash2"] == digest, "Changed resource " + rel)
    print(f"Verified {pages} executable pages, Info.plist, resource seal and {len(files)} resources.")


if __name__ == "__main__":
    import sys
    verify_bundle(Path(sys.argv[1]))
