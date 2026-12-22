"""Supply the retail pixel tables at build time, outside the source tree in Git."""
from hashlib import sha256


FX = "src/fx.c"
FIRE = "src/overlays/o143/overlay_143.c"
# Start of each unit's .data in its own cartridge.
OFFSETS = {
    "us": {FX: 0xA7380, FIRE: 0x1FDC558},
    "pal": {FX: 0xA7600, FIRE: 0x1FD6B80},
    "jpn": {FX: 0xA7290, FIRE: 0x1FD3980},
}
# Unit, offset in .data, byte count, bytes per C element, SHA-256.
TABLES = {
    "font": (FX, 620, 318, 1, "4c4d789690770af6216cb4e9dbc8ce6a0b31bd36e3c9f2902d00f0ec54d5369c"),
    "digits": (FX, 996, 68, 4, "e4a91dbbd332f1d4dacf809099b82c3fd8195e5028fd07ba4115bcffb1bc2d52"),
    "fire": (FIRE, 0, 896, 1, "4ac88029c9390ca1d9cb615505e140d7a39533a8b50a8e33b83681916690a4f4"),
}


def initializer(raw, width):
    """Format one C initializer fragment, preserving big-endian word boundaries."""
    if not raw or len(raw) % width:
        raise ValueError("Invalid pixel table length")
    words = ("0x" + raw[i:i+width].hex() for i in range(0, len(raw), width))
    entries = list(words)
    return "".join("    " + ", ".join(entries[i:i+12]) + ",\n"
                   for i in range(0, len(entries), 12))


def write_headers(tree, region, rom):
    headers = {}
    for name, (source, start, size, width, digest) in TABLES.items():
        offset = OFFSETS[region][source] + start
        raw = rom[offset:offset+size]
        if len(raw) != size or sha256(raw).hexdigest() != digest:
            raise ValueError(f"Unexpected {name} pixels for {region}")
        headers[name] = initializer(raw, width)
    dest = tree / "include/jfg_pixels"
    dest.mkdir(parents=True, exist_ok=True)
    for name, content in headers.items():
        (dest / f"{name}.h").write_text(content, encoding="ascii")


if __name__ == "__main__":
    from regional import ROOT, read_rom
    write_headers(ROOT, "us", read_rom("us"))
