#!/usr/bin/env python3
"""Fetch one member of a remote zip with HTTP range reads (the central directory, then the member), without
downloading the archive. Used for libgcc.a from the 850 MB Windows NDK.

    python tools/zipmember.py URL MEMBER OUT
"""
import struct
import subprocess
import sys
import zlib


def main():
    url, member, out = sys.argv[1:4]

    def get(a, b):
        return subprocess.run(["curl", "-sfL", "-r", f"{a}-{b - 1}", url], capture_output=True, check=True).stdout

    head = subprocess.run(["curl", "-sfIL", url], capture_output=True, text=True, check=True).stdout
    size = int([x for x in head.splitlines() if x.lower().startswith("content-length")][-1].split()[1])
    tail = get(max(0, size - 65536), size)
    e = tail.rindex(b"PK\x05\x06")
    cd_size, cd_off = struct.unpack_from("<II", tail, e + 12)
    cd = get(cd_off, cd_off + cd_size)
    p = 0
    while p < len(cd):
        method, = struct.unpack_from("<H", cd, p + 10)
        crc, csize, usize, nlen, xlen, clen = struct.unpack_from("<IIIHHH", cd, p + 16)
        off, = struct.unpack_from("<I", cd, p + 42)
        if cd[p + 46:p + 46 + nlen].decode() == member:
            hn, hx = struct.unpack_from("<HH", get(off, off + 30), 26)
            data = get(off + 30 + hn + hx, off + 30 + hn + hx + csize)
            data = zlib.decompress(data, -15) if method == 8 else data
            if zlib.crc32(data) & 0xFFFFFFFF != crc or len(data) != usize:
                sys.exit(f"{member}: bad CRC or size")
            with open(out, "wb") as f:
                f.write(data)
            return
        p += 46 + nlen + xlen + clen
    sys.exit(f"{member} isn't in {url}")


if __name__ == "__main__":
    main()
