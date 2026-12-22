"""Read the US RunLink reference tables and resolve imports in regional ELF objects."""
from dataclasses import dataclass
from hashlib import sha256
from io import BytesIO
import json
from pathlib import Path
import struct

from elftools.elf.elffile import ELFFile

from regional import HEADER, require

BASE_ADDRESS = 0x80000450
MAIN_RELOC_TABLE = 0x1ECF220
OVERLAY_ROM_TABLE = 0x1ED0270
OVERLAY_TABLE = 0x1ED2780
OVERLAY_DATA_BASE = 0x1ED3B20
SYMBOL_OFFSETS = 0x1FEB040
SYMBOL_NAMES = 0x1FED550


@dataclass
class RelocationEntry:
    """8-byte relocation entry"""
    symbol_index: int      # Index into overlayRomTable
    target_offset: int     # Offset in overlay where patch is applied
    reloc_type: int        # Source type (0=external, 1=local, 2=jump, 3=data)
    patch_type: int        # Patch type (2=word, 4=jal, 5=hi16, 6=lo16)

    @classmethod
    def from_bytes(cls, data: bytes) -> 'RelocationEntry':
        symbol_index, info = struct.unpack(">II", data)
        target_offset = (info >> 8) & 0xFFFFFF
        patch_type = (info >> 4) & 0xF
        reloc_type = info & 0xF
        return cls(symbol_index, target_offset, reloc_type, patch_type)


@dataclass
class OverlayHeader:
    """32-byte overlay header from overlay table"""
    vram_base: int
    rom_offset: int  # Relative to overlay_data_base
    text_size: int
    data_size: int
    bss_size: int
    reloc_table_size: int
    secondary_reloc_size: int
    init_function: int
    resume_function: int


class USReference:
    """Use the verified US symbol table to identify regional RunLink targets."""

    def __init__(self, rom):
        self.rom = rom

    def get_symbol_name(self, index):
        require(0 <= index < 2371, f"Invalid US symbol {index}")
        offset, = struct.unpack_from(">I", self.rom, SYMBOL_OFFSETS + 4 * index)
        start = SYMBOL_NAMES + offset
        return self.rom[start:self.rom.index(b"\0", start)].decode("ascii")

    def get_overlay_header(self, slot):
        require(1 <= slot <= 157, f"Invalid overlay {slot}")
        return OverlayHeader(*HEADER.unpack_from(self.rom, OVERLAY_TABLE + (slot - 1) * HEADER.size))

    def get_relocation_entries(self, slot, secondary=False):
        header = self.get_overlay_header(slot)
        start = OVERLAY_DATA_BASE + header.rom_offset + header.text_size + header.data_size
        size = header.reloc_table_size
        if secondary:
            start += size
            size = header.secondary_reloc_size
        require(size % 8 == 0, f"Invalid relocation size for overlay {slot}")
        return [RelocationEntry.from_bytes(self.rom[i:i + 8]) for i in range(start, start + size, 8)]


def covered(intervals, address):
    return any(start <= address < end for start, end in intervals)


def trap_names(path, data):
    proof = Path(str(path) + ".traps.json")
    if not proof.is_file():
        raise ValueError(f"Missing original trap names for {path}. Recompile this object.")
    saved = json.loads(proof.read_text())
    if sha256(data).hexdigest() != saved["sha256"]:
        raise ValueError(f"Stale trap names for {path}")
    return saved["names"]


def object_bindings(path, intervals, text, overlay, tables=None):
    """Collect actual import names and local section targets, ignoring fallback."""
    data = path.read_bytes()
    if tables is None:
        tables = {}
    elf = ELFFile(BytesIO(data))
    traps = None
    actual = []
    for kind in ("text", *tables):
        relocs = elf.get_section_by_name(".rel." + kind)
        if relocs is None:
            continue
        symbols = elf.get_section(relocs["sh_link"])
        for rel in relocs.iter_relocations():
            offset = rel["r_offset"]
            if kind == "text":
                if not covered(intervals, text + offset):
                    continue
            else:
                start, end = tables[kind]
                if start + offset + 4 > end:
                    raise ValueError(f"RunLink relocation outside {path} .{kind}")
                offset += start - text
            index = rel["r_info_sym"]
            symbol = symbols.get_symbol(index)
            if overlay:
                section = symbol["st_shndx"]
                name = elf.get_section(section).name if isinstance(section, int) else symbol.name
            elif symbol["st_shndx"] == "SHN_UNDEF" and (
                (symbol.name == "TrapDanglingJump" and rel["r_info_type"] == (4 if kind == "text" else 2))
                or (symbol.name == "gUnresolvedSymbolAddr" and kind == "text" and rel["r_info_type"] in (5, 6))
            ):
                if traps is None:
                    traps = trap_names(path, data)
                name = traps.get(str(index), symbol.name)
            else:
                continue
            actual.append([offset, rel["r_info_type"], name])
    return sorted(actual)


def compare(src, expected, actual):
    if expected != actual:
        for i in range(max(len(expected), len(actual))):
            want = expected[i] if i < len(expected) else None
            got = actual[i] if i < len(actual) else None
            if want != got:
                raise ValueError(f"RunLink mismatch in {src}. Expected {want}, got {got}")
