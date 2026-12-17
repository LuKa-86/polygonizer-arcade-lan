"""pe_fixed_stamp.py -- make Windows programs REPRODUCIBLE after strip: strip writes the current time into each program's header
(and a checksum over it), so every build of the same source was a different file -- unknown to an antivirus each time, and a
version it had cleared came back as a stranger. This puts a fixed time in its place (the source's last commit, or
SOURCE_DATE_EPOCH) and recomputes the PE checksum. Usage: python pe_fixed_stamp.py <program.exe>...
"""
import os, struct, subprocess, sys

def stamp() -> int:
    if os.environ.get("SOURCE_DATE_EPOCH"):
        return int(os.environ["SOURCE_DATE_EPOCH"])
    try:
        here = os.path.dirname(os.path.abspath(__file__))
        return int(subprocess.run(["git", "-C", here, "log", "-1", "--format=%ct"], capture_output=True, text=True, check=True).stdout)
    except Exception:
        return 0

def checksum(d: bytes, at: int) -> int:
    """The PE checksum: 16-bit one's-complement-style sum of the file (its own field counted as 0), plus the file's length."""
    s = 0
    n = len(d) - len(d) % 2
    words = struct.unpack_from("<%dH" % (n // 2), d)
    skip = at // 2
    for i, w in enumerate(words):
        if i == skip or i == skip + 1:
            continue
        s += w
        s = (s & 0xFFFF) + (s >> 16)
    if len(d) % 2:
        s += d[-1]; s = (s & 0xFFFF) + (s >> 16)
    s = (s & 0xFFFF) + (s >> 16)
    return (s + len(d)) & 0xFFFFFFFF

def fix(path: str, t: int) -> None:
    d = bytearray(open(path, "rb").read())
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    assert d[pe:pe + 4] == b"PE\0\0", path
    struct.pack_into("<I", d, pe + 8, t)                 # COFF header: TimeDateStamp
    ck = pe + 24 + 64                                   # optional header: CheckSum (same offset for PE32 and PE32+)
    struct.pack_into("<I", d, ck, 0)
    struct.pack_into("<I", d, ck, checksum(bytes(d), ck))
    open(path, "wb").write(d)

if __name__ == "__main__":
    t = stamp()
    for p in sys.argv[1:]:
        fix(p, t)
        print(f"{p}: fixed stamp {t}")
