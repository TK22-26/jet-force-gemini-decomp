#!/usr/bin/env python3
"""Mark the project's big-endian MIPS III relocatables as MIPS II for linking."""
from pathlib import Path
import struct
import sys


def patch(path):
    """Change only the ISA tag in e_flags, preserving all compiler output sections."""
    with Path(path).open("r+b") as obj:
        header = obj.read(52)
        if (len(header) != 52 or header[:7] != b"\x7fELF\x01\x02\x01" or
                struct.unpack_from(">HHI", header, 16) != (1, 8, 1) or
                struct.unpack_from(">H", header, 40)[0] != len(header)):
            raise ValueError(f"Expected a big-endian ELF32 MIPS relocatable: {path}")
        if header[0x24] != 0x20:
            raise ValueError(f"Expected the IDO MIPS III architecture tag: {path}")
        shoff = struct.unpack_from(">I", header, 32)[0]
        stride, count = struct.unpack_from(">HH", header, 46)
        length = obj.seek(0, 2)
        if shoff < len(header) or stride != 40 or not count or shoff + count * stride > length:
            raise ValueError(f"Invalid ELF section table: {path}")
        obj.seek(0x24)
        obj.write(b"\x10")


if __name__ == "__main__":
    patch(sys.argv[1])
