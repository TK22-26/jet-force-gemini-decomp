"""Compile and link RunLink overlays for the PAL and Japanese cartridges."""
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from io import BytesIO
from pathlib import Path
import re
import struct

from elftools.elf.elffile import ELFFile

import region_units as units
import regional
import runlink
from runlink import OVERLAY_DATA_BASE, OVERLAY_ROM_TABLE, RelocationEntry
from regional import digest, require

# Complete C translation units reviewed against the US reference. Changes to
# this list require fresh regional evidence and review of both commitments.
CANDIDATES = (
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14,
    15, 16, 17, 18, 19, 20, 22, 23, 24, 25, 26, 27, 28, 29,
    30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43,
    44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 57, 58,
    59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72,
    73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86,
    87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100,
    101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114,
    115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128,
    129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142,
    143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156,
    157,
)
PINS = {
    "pal": "b0a78ee347dab11d32b1ea46f5933a553b57c7532388f1c39aa2ebebfb77a346",
    "jpn": "f807f4578d95950553d546e7e78de7df777a9aefdab5d766a1f5441f5a6c3925",
}
KINDS = (".text", ".data", ".rodata", ".bss")

# Regional variants with independently reviewed changes to timing, message
# numbers, token limits, heap allocation, motion and flash colour. Where code
# moved, use the ordered external records in each stream. All actual offsets
# are still taken from the regional cartridge and checked against IDO output.
VARIANTS = {
    "pal": {
        3, 6, 7, 8, 9, 10, 13, 14, 15, 16, 17, 18, 19, 20,
        22, 25, 29, 31, 32, 37, 39, 40, 41, 42, 43, 47, 48, 50,
        51, 52, 53, 55, 57, 58, 59, 61, 62, 63, 67, 68, 69, 72,
        74, 75, 77, 82, 83, 84, 86, 87, 90, 91, 92, 93, 95, 96,
        97, 100, 101, 102, 104, 105, 106, 107, 108, 109, 112, 113, 114, 115,
        116, 118, 120, 124, 126, 127, 128, 129, 131, 143,
    },
    "jpn": {
        3, 6, 7, 8, 9, 13, 14, 15, 16, 17, 18, 22, 31, 32,
        37, 40, 42, 48, 53, 57, 59, 61, 62, 63, 68, 69, 75, 82,
        96, 97, 104, 116, 118, 119, 120, 127, 146,
    },
}


def source(slot):
    return f"src/overlays/o{slot}/overlay_{slot}.c"


def compile_objects(region, folder, slots, *, rom):
    folder.mkdir(parents=True, exist_ok=True)
    flags = [*units.DEFINES, f"-DVERSION_{region}", '-DBUILD_VERSION_STRING="2.0I"']
    flags.extend("-I" + item for item in units.INCLUDES)

    def compile_one(slot):
        path = source(slot)
        obj = folder / f"o{slot}.o"
        units.compile_file(tree, path, obj, flags, ["-O2", "-mips1"])
        return str(slot), ELFFile(BytesIO(obj.read_bytes()))

    sources = (source(slot) for slot in slots)
    with units.source_tree(sources, region=region, rom=rom) as tree, ThreadPoolExecutor(5) as pool:
        return dict(pool.map(compile_one, slots))


def word(data, offset):
    return struct.unpack_from(">I", data, offset)[0]


def debug_names(rom, layout):
    # Regional debug dictionaries contain extra entries. Their ordinal
    # positions do not index the release RunLink reference table.
    names = {}
    for pos in range(layout.symbols, layout.names, 4):
        offset = word(rom, pos)
        if offset == 0 and pos != layout.symbols:
            continue
        start = layout.names + offset
        end = rom.find(b"\0", start, start + 256)
        require(end > start, f"Invalid debug name offset at {pos:#x}")
        names[rom[start:end].decode("ascii")] = offset
    return names


def jump_target(text, offset):
    instruction = word(text, offset)
    require(instruction >> 26 in (2, 3), f"Expected direct jump at {offset:#x}")
    return (instruction & 0x3FFFFFF) << 2


# These two PAL-only release entries do not exist in the US import table.
# Their address-based names are the definitions in gameVi.c. Neither name
# claims a recovered spelling from the original debug dictionary.
PAL_VI = {
    2152: ("D_800FE70B", 0x800FE70B, 0xFFF4D8DB),
    2153: ("D_800FE70C", 0x800FE70C, 0xFFF4D8DC),
}
PAL_VI_SITES = {
    32: {0x115C: (5, 2152), 0x1160: (6, 2152), 0x1194: (5, 2153), 0x1198: (6, 2153),
         0x1250: (5, 2152), 0x1254: (6, 2152), 0x1288: (5, 2153), 0x128C: (6, 2153),
         0x1D3C: (5, 2152), 0x1D40: (6, 2152), 0x1D44: (5, 2153), 0x1D4C: (6, 2153)},
    82: {0xA38: (5, 2152), 0xA3C: (6, 2152), 0xA70: (5, 2153), 0xA74: (6, 2153),
         0xBDC: (5, 2152), 0xBE0: (6, 2152), 0xC14: (5, 2153), 0xC18: (6, 2153),
         0xDD4: (5, 2152), 0xDF0: (6, 2152), 0xE14: (5, 2153), 0xE1C: (6, 2153)},
    127: {0x310: (5, 2152), 0x314: (6, 2152), 0x348: (5, 2153), 0x34C: (6, 2153),
          0x648: (5, 2152), 0x64C: (6, 2152), 0x670: (5, 2153), 0x678: (6, 2153)},
}


# PAL exports both FOV accessors earlier in the release table. They still
# bracket camOverrideProjScales in the independently linked camera object.
PAL_CAMERA = {
    605: (348, 0x3F374, 0x3F4B0, "camGetFOV"),
    606: (607, 0x3F384, 0x3F4C0, "camOverrideProjScales"),
    607: (347, 0x3F3A4, 0x3F4E0, "camSetFOV"),
}


# Japanese release indices of sprintf and fontPrintXY are reversed.
# Their entry points are independently reproduced in the resident link.
JPN_SCORE = {
    821: (819, 0x6F858, 0x6F8E0, "fontPrintXY"),
    822: (818, 0x63598, 0x635D8, "sprintf"),
}


def check_score_resident(folder, meta):
    if meta["region"] != "jpn" or "69" not in meta["units"]:
        return
    symbols = units.symbols(folder / "resident.elf")
    for _, _, raw, name in JPN_SCORE.values():
        require(symbols.get(name) == 0x80000450 + raw, f"Changed Japanese scoreboard binding {name}")


def check_camera_resident(folder, meta):
    if meta["region"] != "pal" or "19" not in meta["units"]:
        return
    symbols = units.symbols(folder / "resident.elf")
    for _, _, raw, name in PAL_CAMERA.values():
        require(symbols.get(name) == 0x80000450 + raw, f"Changed PAL camera binding {name}")


def check_vi_resident(folder, meta):
    """Resolve the PAL-only release references in the fresh C-only VI link."""
    if meta["region"] != "pal" or not any(str(n) in meta["units"] for n in PAL_VI_SITES):
        return
    elf = ELFFile(BytesIO((folder / "resident.elf").read_bytes()))
    table = elf.get_section_by_name(".symtab")
    bss = elf.get_section_index(".gameVi.bss")
    require(bss is not None and table is not None, "Missing PAL VI symbol evidence")
    for name, address, raw in PAL_VI.values():
        symbols = table.get_symbol_by_name(name)
        require(len(symbols or []) == 1 and symbols[0]["st_value"] == address and
                symbols[0]["st_shndx"] == bss and
                address == 0x800B0E30 + (raw & 0xFFFFF), f"Moved PAL VI import {name}")
    # viSetTiming applies twice the signed inset to the active height.
    # viFrameSync tests the following byte, calls viSetTiming, then clears it.
    text = elf.get_section_by_name(".gameVi.text")
    require(text is not None, "Missing PAL VI code")
    for start, size, expected in (
        (0x80054F9C, 24, "e6051cb5280af00eec45f6dce52db4e8ade50185c3fc82ce84ff7c2b9e2cd770"),
        (0x80055318, 36, "fbb9bb710c61f3fa72b012172971cc45e52e4d8d1789b6a1cfb3d337746f594b"),
    ):
        pos = start - text["sh_addr"]
        require(pos >= 0 and digest(text.data()[pos:pos + size]) == expected, "Changed PAL VI access")


# Japanese map selection sets the flag read by main.c and reset in
# charControl.c. The pause menu shares a save flag with packSaveGameEprom.
# Both names reflect the resolved addresses in the Japanese resident link.
JPN_GLOBALS = {
    1953: ("D_800A317C", 0x800A317C, 0xFFD02C5C),
    2010: ("D_800FDEF0", 0x800FDEF0, 0xFFF4D490),
}
JPN_GLOBAL_SITES = {
    9: {0x99C: (5, 1953), 0x9A0: (6, 1953)},
    18: {
        0x254C: (5, 2010), 0x2554: (6, 2010), 0x3928: (5, 2010), 0x3934: (6, 2010),
        0x39C0: (5, 2010), 0x39C4: (6, 2010),
    },
}
JPN_BASES = {0xFFD: ("main_DATA_START", 0x800A0520), 0xFFF: ("main_BSS_START", 0x800B0A60)}


def check_japanese_globals(folder, meta):
    if meta["region"] != "jpn" or not any(str(n) in meta["units"] for n in JPN_GLOBAL_SITES):
        return
    elf = ELFFile(BytesIO((folder / "resident.elf").read_bytes()))
    table = elf.get_section_by_name(".symtab")
    require(table is not None, "Missing Japanese symbol evidence")
    for name, address, raw in JPN_GLOBALS.values():
        symbols = table.get_symbol_by_name(name)
        require(len(symbols or []) == 1 and symbols[0]["st_value"] == address and
                address == JPN_BASES[raw >> 20][1] + (raw & 0xFFFFF), f"Moved Japanese global {name}")
    # Match LUI and LW/SW, including the sign extension of the low offset.
    lw, sw = 35, 43
    for index, section, site, operation, distance in (
        (1953, ".main.text", 0x800461C8, lw, 4),
        (1953, ".charControl.text", 0x800329CC, sw, 8),
        (2010, ".saves.text", 0x8004BBD4, sw, 16),
    ):
        text = elf.get_section_by_name(section)
        require(text is not None, f"Missing {section}")
        pos = site - text["sh_addr"]
        require(distance <= pos <= text["sh_size"] - 4, f"Missing access at {site:#x}")
        high, low = word(text.data(), pos - distance), word(text.data(), pos)
        displacement = struct.unpack_from(">h", text.data(), pos + 2)[0]
        require(high >> 26 == 15 and low >> 26 == operation and high >> 16 & 31 == low >> 21 & 31 and
                ((high & 0xFFFF) << 16) + displacement == JPN_GLOBALS[index][1],
                f"Changed access at {site:#x}")


def check_imports(imports, region=None):
    """Require independent ordering of release indices and section targets."""
    pairs = {}
    named = {}
    for us_index, index, us_target, target, name, offset in imports:
        if region == "jpn" and index in JPN_GLOBALS:
            label, _, raw = JPN_GLOBALS[index]
            require((us_index, us_target, target, name, offset) == (None, None, raw, label, None),
                    "Invalid Japanese global import")
            continue
        if region == "jpn" and index == JPN_TIMER[0]:
            require((us_index, us_target, index, target, name, offset) == (None, None, *JPN_TIMER, None),
                    "Invalid Japanese timer renderer")
            continue
        if region == "jpn" and name == "frontGetHourTime":
            require((us_index, index, us_target, target) == (1932, 1933, 0x6017AC, 0x60185C),
                    "Invalid Japanese timer formatter")
        if us_index is None or (region == "pal" and index in PAL_VI):
            require(region == "pal" and index in PAL_VI, "Unexpected PAL-only VI index")
            label, _, raw = PAL_VI[index]
            require((us_index, us_target, target, name, offset) == (None, None, raw, label, None),
                    "Invalid PAL-only VI import")
            continue
        value = (index, us_target, target, name)
        named[name] = (us_target, target)
        require(pairs.setdefault(us_index, value) == value, f"Conflicting binding for {name}")
        require(us_target >> 20 == target >> 20, f"Changed import module for {name}")
    if "arithmeticSums" in named:
        # No debug string survives in either region. Both release entries
        # address the same BSS location relative to the named overlay 2 data.
        require("refractDelay" in named and
                all(b - a == 0x84 for a, b in zip(named["arithmeticSums"], named["refractDelay"])),
                "Unconfirmed arithmeticSums BSS anchor")
    order = sorted(pairs)
    if region == "jpn" and "numberOfPlayers" in named and "frontgfx" in named:
        # These adjacent imports exchanged positions in Japan. They belong
        # to different modules. The frontgfx pointer still precedes frontmtx.
        require(pairs.get(1909) == (1912, 0xFFF4E848, 0xFFF4E858, "frontgfx") and
                pairs.get(1910) == (1911, 0xFFD04970, 0xFFD049C0, "numberOfPlayers") and
                named.get("frontmtx") == (0xFFF4E84C, 0xFFF4E85C),
                "Unconfirmed Japanese player count and display list imports")
        i = order.index(1909)
        order[i:i + 2] = [1910, 1909]
    if region == "jpn" and "sprintf" in named and "fontPrintXY" in named:
        require(all(pairs.get(old) == entry for old, entry in JPN_SCORE.items()),
                "Unconfirmed Japanese scoreboard imports")
        i = order.index(821)
        order[i:i + 2] = [822, 821]
    by_index = [pairs[i][0] for i in order]
    by_target = [v[2] for v in sorted(pairs.values(), key=lambda v: v[1])]
    require(len(by_index) == len(set(by_index)), "Duplicate regional import indices")
    if region == "pal" and ("camGetFOV" in named or "camSetFOV" in named):
        require(all(pairs.get(old) == entry for old, entry in PAL_CAMERA.items()),
                "Unconfirmed PAL camera imports")
        # The two out-of-order indices are pinned above. Keep all three in
        # the independent destination address and uniqueness checks.
        by_index.remove(347)
        by_index.remove(348)
    if region == "jpn" and "fontUseFont" in named:
        # Japan's fixed-font setter moved in the import list. Both the setter
        # and fontColour still occur consecutively in resident code.
        require(pairs.get(818) == (961, 0x6F804, 0x6F884, "fontUseFont") and
                pairs.get(819) == (816, 0x6F818, 0x6F8A0, "fontColour"),
                "Unconfirmed Japanese font references")
        by_index.remove(961)
    if region == "jpn":
        for old, binding in JPN_MOVED.items():
            if old in pairs or binding[3] in named:
                require(pairs.get(old) == binding, f"Unconfirmed Japanese release entry {binding[3]}")
                by_index.remove(binding[0])
    require(by_index == sorted(by_index), "Inconsistent regional import indices")
    require(by_target == sorted(set(by_target)), "Inconsistent regional import targets")


def check_unnamed_function(us, rom, layout, old_index, index):
    """Corroborate the absent overlay 36 import name using the release code."""
    def span(image, table, ordinal):
        start = word(image, table + 4 * ordinal)
        require(start < 0xA0000 and word(image, table + 4 * ordinal - 4) == start - 12
                and word(image, table + 4 * ordinal + 4) == start + 0x84,
                "Changed arithmeticFunction release boundaries")
        return struct.unpack_from(">33I", image, 0x1050 + start)

    old = span(us.rom, OVERLAY_ROM_TABLE, old_index)
    current = span(rom, layout.refs, index)
    for site, (a, b) in enumerate(zip(old, current)):
        # Only the static pointer displacement and direct-call destinations
        # differ. These comparisons never change any linker input.
        if site == 3:
            require(a >> 16 == b >> 16, "Changed address load")
        elif a >> 26 == 3:
            require(b >> 26 == 3, "Changed direct call")
        else:
            require(a == b, "Unconfirmed arithmeticFunction code")


# In Japan the timer renderer moved into menu.c. Its release-table entry
# is unique to Japan. Both callers and the renderer are built independently.
JPN_TIMER = (986, 0x5A4FC, "frontPrintFixedWidthTime")
JPN_TIMER_SITES = {14: (0x32E8,), 18: (0x9E4, 0xB44, 0xC30), 40: (0x1660,), 42: (0xA14, 0xA40)}


# These entries moved away from their US positions in the export table.
# Their resident functions and the order of encoded targets remain known.
JPN_MOVED = {
    475: (803, 0x480AC, 0x4800C, "mainSaveGlobalFlags"),
    814: (1031, 0x7033C, 0x703F0, "fontWindowSize"),
    815: (1033, 0x703F8, 0x704AC, "fontWindowColour"),
    817: (1039, 0x70A5C, 0x70B10, "fontWindowDraw"),
}


def check_timer_resident(folder, meta):
    if meta["region"] != "jpn" or not any(str(n) in meta["units"] for n in JPN_TIMER_SITES):
        return
    symbols = units.symbols(folder / "resident.elf")
    for _, _, raw, name in JPN_MOVED.values():
        require(symbols.get(name) == 0x80000450 + raw, f"Changed Japanese release binding {name}")
    _, raw, name = JPN_TIMER
    require(symbols.get(name) == 0x80000450 + raw,
            "Changed Japanese timer renderer")
    if "42" in meta["units"]:
        funcs = meta["units"]["6"]["functions"]
        require(funcs.get(str(0x185C)) == "frontGetHourTime", "Changed Japanese timer formatter")


# Each profile gives the number of distinct retained exports, US-only
# names, and US minus Japanese reference counts for each relocation type.
# Additional names are checked separately at their exact sites in records().
JPN_IMPORTS = {
    6: (27, {"viFramesPerSecond"}, {
        ("viFramesPerSecond", 5): 2, ("viFramesPerSecond", 6): 2,
        ("numberOfPlayers", 5): -1, ("numberOfPlayers", 6): -1,
    }),
    7: (33, {"frontGetLanguage", "fontGetLine"}, {
        ("frontGetLanguage", 4): 2, ("fontGetLine", 4): 2,
    }),
    9: (62, {"sprintf"}, {
        ("amSndPlay", 4): 1, ("sprintf", 4): 2, ("frontgfx", 5): 2, ("frontgfx", 6): 2,
        ("fontPrintXY", 4): 2,
    }),
    14: (70, {"mainSaveGame"}, {
        ("mainSaveGame", 4): 1, ("front_text", 5): 4, ("front_text", 6): 4,
        ("frontgfx", 5): 5, ("frontgfx", 6): 5, ("fontUseFont", 4): 2, ("sprintf", 4): 1,
        ("currentobjects", 5): -1, ("fontPrintXY", 4): 5,
    }),
    31: (66, set(), {
        ("fontColour", 4): -2, ("fontPrintXY", 4): -2, ("sprintf", 4): 2, ("fontUseFont", 4): 4,
        ("front_text", 5): -1, ("front_text", 6): -1, ("viGetVideoMode", 4): -1,
    }),
    37: (64, {"globalflags"}, {
        ("fontColour", 4): 4, ("globalflags", 5): 1, ("globalflags", 6): 1, ("amSndPlay", 4): 2,
    }),
    18: (93, {"fontUseFont"}, {
        ("sprintf", 4): 3, ("frontDrawObj", 4): 4, ("frontgfx", 5): 3, ("frontgfx", 6): 3,
        ("frontmtx", 5): -1, ("frontmtx", 6): -1, ("fontUseFont", 4): 6, ("mainGetGameFlag", 4): -2,
        ("texDPTextureX", 4): -1, ("fontPrintXY", 4): 5, ("camStandardOrtho", 4): -1,
    }),
    40: (36, {"fontUseFont"}, {
        ("front_text", 5): 1, ("front_text", 6): 1, ("fontPrintXY", 4): 10, ("fontUseFont", 4): 5,
    }),
    42: (43, set(), {("front_text", 5): 1, ("front_text", 6): 1, ("amSndPlay", 4): -1}),
    62: (72, set(), {
        ("amSndPlay", 4): 1, ("sprintf", 4): 4, ("front_text", 5): 7, ("front_text", 6): 7,
        ("deathMatchType", 5): 2, ("deathMatchType", 6): 2, ("deathMatchObjectList", 5): 1,
        ("deathMatchObjectList", 6): 1, ("deathMatchTime", 5): 3, ("deathMatchTime", 6): 3,
        ("radarMode", 5): 2, ("radarMode", 6): 2,
    }),
    75: (29, {"fontUseFont"}, {("fontUseFont", 4): 4}),
}


def japanese_imports(slot, us, rom, layout, original, current):
    """Pair distinct exports by encoded destination, independently of IDO.

    Reject an unreviewed count change before comparing the resulting
    ordered sites with the object. check_imports also checks release indices
    and destinations against all other overlays in the same image.
    """
    count, removed, expected = JPN_IMPORTS[slot]

    def targets(entries, image, table):
        indices = {e.symbol_index for e in entries}
        addresses = {word(image, table + 4 * i): i for i in indices}
        require(len(addresses) == len(indices) == count, f"Unexpected exports in overlay {slot}")
        return [addresses[address] for address in sorted(addresses)]

    retained = [e for e in original if us.get_symbol_name(e.symbol_index) not in removed]
    old = targets(retained, us.rom, OVERLAY_ROM_TABLE)
    new = targets(current, rom, layout.refs)
    lookup = dict(zip(new, old))
    records = {(e.symbol_index, e.patch_type): e for e in original}
    paired = []
    for entry in current:
        key = (lookup[entry.symbol_index], entry.patch_type)
        require(key in records, f"Changed Japanese relocation type in overlay {slot}")
        paired.append(records[key])
    changes = Counter((us.get_symbol_name(e.symbol_index), e.patch_type) for e in original)
    changes.subtract((us.get_symbol_name(e.symbol_index), e.patch_type) for e in paired)
    require({key: n for key, n in changes.items() if n} == expected, f"Changed Japanese uses in overlay {slot}")
    return paired


def shape(stream):
    return [(e.target_offset, e.patch_type, e.reloc_type) for e in stream]


def start_screen_imports(layout):
    """Extra text and language references absent from the US start screen.

    Each tuple gives the patch type, US release symbol index and name.
    The regional dictionary confirms the names and the regional object must
    independently use them at every high/low pair or call site.
    """
    if layout == regional.profile("pal"):
        additions = {
            0x12C: (5, 1914, "frontendptrs"), 0x130: (6, 1914, "frontendptrs"),
            0x138: (4, 747, "frontGetLanguage"), 0x508: (4, 746, "frontSetLanguage"),
        }
        text_reads = (0x14C, 0x510, 0xB14)
    else:
        additions = {}
        text_reads = (0x130, 0xA74)
    for site in text_reads:
        additions[site] = (5, 1979, "front_text")
        additions[site + 4] = (6, 1979, "front_text")
    return additions


def records(slot, us, rom, layout, names, header, sizes, variant):
    _, rel, length, data, _, primary, secondary, _, _ = header
    start = layout.data + rel
    text = rom[start:start + length]
    pos = start + length + data
    bases = {0: ".text", length: ".data", length + data: ".bss"}
    if sizes[".rodata"]:
        bases[length + sizes[".data"]] = ".rodata"
    sites, imports, jumps = [], [], []
    additions = start_screen_imports(layout) if slot == 63 else {}
    # Boy and Girl now fade relative to the character at high zoom, predict
    # strafe speed before walking and compare yaw with wraparound.
    if slot in (15, 16):
        pal = layout == regional.profile("pal")
        if slot == 15:
            fade, power, walk, swim = (0x7DC, 0x2D3C, 0x3210, 0x7608) if pal else (0x7DC, 0x2D50, 0x3224, 0x7600)
        else:
            fade, power, walk, swim = (0x808, 0x298C, 0x2EC4, 0x6A00) if pal else (0x808, 0x29A0, 0x2ED8, 0x69F8)
        additions[fade] = (4, 521, "controlFadePlayer")
        additions[power] = (4, 319, "Powerf")
        for site in (walk, swim):
            additions[site] = (4, 485, "mathDiffAngle")
    if slot == 17:
        angles = (0x3060, 0x3F4C, 0x5E50) if layout == regional.profile("pal") else (0x307C, 0x3F64, 0x5E50)
        for site in angles:
            additions[site] = (4, 485, "mathDiffAngle")
    # Both releases disable pause when the chest closes. PAL also tests
    # for a request to end the hint text before starting that animation.
    if slot == 82:
        if layout == regional.profile("pal"):
            additions = {0xD2C: (4, 1940, "hinttextTriedToEnd"), 0xDA0: (4, 519, "mainPauseDisable")}
        else:
            additions = {0xCCC: (4, 519, "mainPauseDisable")}
    if slot == 69 and layout == regional.profile("jpn"):
        # Draw four shared Japanese labels, then a shadow pass for each
        # player's numbers before the regular coloured number pass.
        additions = {0x1A00: (4, 819, "fontColour"), 0x1C7C: (4, 819, "fontColour")}
        for site in (0x1A54, 0x1AA4, 0x1AF4, 0x1B44, 0x1CB0, 0x1CE4, 0x1D18, 0x1D50):
            additions[site] = (4, 821, "fontPrintXY")
        for site in (0x1C90, 0x1CC4, 0x1CF8, 0x1D30):
            additions[site] = (4, 822, "sprintf")
    extra_globals = {}
    timer = set()
    if layout == regional.profile("jpn"):
        timer = set(JPN_TIMER_SITES.get(slot, ()))
        extra_globals = dict(JPN_GLOBAL_SITES.get(slot, {}))
        if slot == 3:
            additions[0x11144] = (5, 1839, "FreeRAM")
            additions[0x11148] = (6, 1839, "FreeRAM")
        if slot == 7:
            for site in (0x1898, 0x19E4, 0x1A40):
                additions[site] = (4, 19, "amSndPlay")
        elif slot == 14:
            additions[0x32C4] = (4, 1932, "frontGetHourTime")
        elif slot == 42:
            additions[0x9C0] = (4, 1932, "frontGetHourTime")
    elif slot == 14:
        additions[0x2F1C] = (4, 747, "frontGetLanguage")
    vi = dict(PAL_VI_SITES.get(slot, {})) if layout == regional.profile("pal") else {}
    for second, size in enumerate((primary, secondary)):
        original = us.get_relocation_entries(slot, bool(second))
        entries = [RelocationEntry.from_bytes(rom[i:i + 8]) for i in range(pos, pos + size, 8)]
        pos += size
        if not variant:
            require(shape(entries) == shape(original), f"Changed record sites for {slot}")
        external = [e for e in original if e.reloc_type == 0]
        # Only reviewed US calls absent from a regional release can be
        # skipped when pairing names. Every actual regional record must
        # still be present in the IDO output.
        omitted = {}
        if slot == 6 and layout == regional.profile("pal") and not second:
            # PAL divides directly by 50 Hz in both clock formatters.
            # Each US routine instead reads viFramesPerSecond once.
            clocks = {0x15F0: 5, 0x15F4: 6, 0x17B0: 5, 0x17B4: 6}
            for entry in external:
                if entry.target_offset in clocks:
                    require(clocks.pop(entry.target_offset) == entry.patch_type and
                            us.get_symbol_name(entry.symbol_index) == "viFramesPerSecond",
                            "Changed US clock reference")
            require(not clocks, "Missing US clock references")
            external = [e for e in external if e.target_offset not in (0x15F0, 0x15F4, 0x17B0, 0x17B4)]
        elif slot == 37 and layout == regional.profile("pal") and not second:
            # Only one selection sound when accepting the save prompt.
            omitted = {0x1898: "amSndPlay", 0x18A4: "amSndPlay"}
        elif slot == 48 and not second:
            omitted = {0x380: "camSetNo", 0x38C: "camSetView"}
        elif slot == 69 and layout == regional.profile("jpn") and not second:
            # Japan moved the four labels out of the player loop.
            omitted = {site: "fontPrintXY" for site in (0x1A30, 0x1A7C, 0x1AC8, 0x1B20)}
        elif slot == 146 and layout == regional.profile("jpn"):
            # No food acquisition or disposal in the Japanese dog mover.
            if second:
                omitted = {0x5F4: "NewFlopsyFunction"}
            else:
                omitted = {0x5E0: "squadsGetClosestFood", 0x608: "objRegisterDependancy",
                           0x9F0: "objFreeObject"}
        if omitted:
            missing = [e for e in external if e.target_offset in omitted]
            require({e.target_offset for e in missing} == set(omitted) and len(missing) == len(omitted)
                    and all(e.patch_type == 4 and us.get_symbol_name(e.symbol_index) == omitted[e.target_offset]
                            for e in missing), f"Changed US-only calls in overlay {slot}")
            external = [e for e in external if e.target_offset not in omitted]
        shared = [e for e in entries if e.reloc_type == 0 and
                  e.target_offset not in additions and e.target_offset not in vi and
                  e.target_offset not in timer and e.target_offset not in extra_globals]
        if slot == 31 and not second and layout == regional.profile("pal"):
            # sprintPlayerFire also tests the camera mode while choosing
            # the closest floor. The two sound branches now share a load.
            sprint_sites = (0x1DE8, 0x1E10, 0x1DC8, 0x1E20)
            group = [e for e in external if e.target_offset in sprint_sites]
            require(tuple(e.target_offset for e in group) == sprint_sites and
                    [us.get_symbol_name(e.symbol_index) for e in group] ==
                    ["amSndPlay", "amSndPlayXYZ", "raceGameSingleScreen", "raceGameSingleScreen"],
                    "Changed sprint obstacle imports")
            index = external.index(group[0])
            require(external[index:index + 4] == group, "Split sprint obstacle imports")
            external[index:index + 4] = group[2:] + group[:2]
        if slot in JPN_IMPORTS and layout == regional.profile("jpn") and not second:
            external = japanese_imports(slot, us, rom, layout, external, shared)
        require([e.patch_type for e in external] == [e.patch_type for e in shared],
                f"Different import stream in overlay {slot}")
        names_by_site = iter(external)
        for entry in entries:
            offset, patch, kind = entry.target_offset, entry.patch_type, entry.reloc_type
            require(offset % 4 == 0 and offset < length + data, f"Invalid site in overlay {slot}")
            if offset >= length and kind == 0:
                # The squad callback arrays mix local and RunLink targets.
                # Their unresolved words must be zero, even for exports in overlay 3 itself.
                local = offset - length
                require(slot == 3 and patch == 2 and word(rom, start + offset) == 0 and
                        (0x1940 <= local < 0x1A18 or 0x1C00 <= local < 0x1CD0),
                        f"Invalid dispatcher pointer in overlay {slot} at {offset:#x}")
            elif offset >= length:
                target_section = bases.get(entry.symbol_index)
                require(kind == 1 and patch == 2 and target_section in (".text", ".data", ".rodata"),
                        f"Unsupported data binding for {slot}")
                address = word(rom, start + offset)
                # The credits table points into .rodata, while jump tables
                # point into .text and the level and window tables into .data.
                extent = sizes[target_section]
                require(address % 4 == 0 and address < extent, "Invalid local table destination")
            index = entry.symbol_index
            if kind == 0 and offset in timer:
                timer.remove(offset)
                expected, raw, name = JPN_TIMER
                require(not second and patch == 4 and index == expected and
                        word(rom, layout.refs + 4 * index) == raw, "Wrong Japanese timer site")
                imports.append([None, index, None, raw, name, None])
                target = "rl_" + name
            elif kind == 0 and offset in extra_globals:
                require(not second and extra_globals.pop(offset) == (patch, index), "Wrong Japanese global site")
                name, _, raw = JPN_GLOBALS[index]
                require(word(rom, layout.refs + 4 * index) == raw, f"Wrong Japanese target {name}")
                imports.append([None, index, None, raw, name, None])
                target = "rl_" + name
            elif kind == 0 and offset in vi:
                require(not second and vi.pop(offset) == (patch, index), "Wrong PAL VI site")
                name, _, expected = PAL_VI[index]
                raw = word(rom, layout.refs + 4 * index)
                require(raw == expected, f"Wrong PAL VI target {name}")
                imports.append([None, index, None, raw, name, None])
                target = "rl_" + name
            elif kind == 0:
                if offset in additions:
                    expected, us_index, expected_name = additions.pop(offset)
                    require(patch == expected and us.get_symbol_name(us_index) == expected_name,
                            f"Unexpected additional import at {offset:#x}")
                else:
                    us_index = next(names_by_site).symbol_index
                # Check the release index and encoded module target against
                # the global order for this region, then the debug dictionary.
                require(layout.refs + 4 * index < layout.headers, "Invalid import index")
                name = us.get_symbol_name(us_index)
                if slot == 36 and name == "arithmeticFunction":
                    check_unnamed_function(us, rom, layout, us_index, index)
                elif slot not in (16, 36) or name != "arithmeticSums":
                    require(name in names and re.fullmatch(r"\w+", name, re.ASCII),
                            f"Missing regional debug name {name}")
                if name == "fontUseFont" and index == 961:
                    # The Japanese routine sets both font fields to 1, ignoring
                    # its argument. Check the whole body up to fontColour.
                    start_font = 0x1050 + word(rom, layout.refs + 4 * index)
                    require(digest(rom[start_font:start_font + 28]) ==
                            "92250dd6a0a254a7eb736aa2b7decfab3317baebf5c1200b54c8ed8ac13a13ac",
                            "Unconfirmed Japanese font setter")
                raw = word(rom, layout.refs + 4 * index)
                old_raw = word(us.rom, OVERLAY_ROM_TABLE + us_index * 4)
                imports.append([us_index, index, old_raw, raw, name, names.get(name)])
                target = "rl_" + name
            elif kind == 1:
                require(index in bases, "Unexpected local base")
                target = bases[index]
            elif kind == 2:
                require(patch == 4, "Unexpected jump relocation")
                target = ".text"
                address = jump_target(text, offset)
                require(address < length, "Local jump outside text")
                jumps.append([offset, address])
            else:
                raise ValueError(f"Unsupported relocation in overlay {slot} at {offset:#x}")
            sites.append([offset, patch, target])
    require(not extra_globals, "Missing Japanese global access")
    require(not timer, "Missing Japanese timer calls")
    require(not vi, "Missing PAL VI references")
    require(not additions, "Missing additional imports")
    return dict(bindings=sorted(sites), imports=imports, jumps=sorted(jumps),
                primary=primary, secondary=secondary,
                relocation_sha256=digest(rom[start + length + data:pos]))


def object_sizes(elf):
    sizes = {kind: 0 for kind in KINDS}
    for sec in elf.iter_sections():
        if sec.name in sizes:
            sizes[sec.name] = sec["sh_size"]
        elif sec["sh_size"] and sec["sh_flags"] & 2:
            require(sec.name == ".reginfo", f"Unexpected allocated section {sec.name}")
        if sec["sh_type"] in ("SHT_REL", "SHT_RELA"):
            require(sec.name in (".rel.text", ".rel.data", ".rel.rodata"), f"Unverified relocations in {sec.name}")
    return sizes


def object_functions(elf):
    """Identify the overlay's actual entry points even when calls use a dispatcher."""
    text = elf.get_section_index(".text")
    return {str(sym["st_value"]): sym.name
            for sym in elf.get_section_by_name(".symtab").iter_symbols()
            if sym["st_info"]["type"] == "STT_FUNC" and sym["st_shndx"] == text}


def check_squad_callbacks(entries):
    """Resolve the external pointers in the squad update, movement and facing tables."""
    if "3" not in entries:
        return
    squad = entries["3"]
    length = squad["sections"][".text"][1]
    targets = {name: raw for _, _, _, raw, name, _ in squad["imports"]}
    sites = {site - length: target[3:] for site, patch, target in squad["bindings"]
             if site >= length and patch == 2 and target.startswith("rl_")}
    require(len(sites) == 44 and len(set(sites.values())) == 16, "Incomplete squad callback tables")
    for offset, name in sites.items():
        raw = targets.get(name)
        require(raw is not None, f"Missing squad callback {name} at {offset:#x}")
        entry = entries.get(str(raw >> 20))
        require(entry is not None and entry["functions"].get(str(raw & 0xFFFFF)) == name,
                f"Wrong squad callback destination {name} at {offset:#x}")


def reference(region, objects, rom, us):
    layout = regional.profile(region)
    require(digest(rom) == layout.rom_sha256, "Incorrect regional cartridge")
    names = debug_names(rom, layout)
    accepted, skipped = {}, {}
    for key, elf in objects.items():
        slot = int(key)
        header = regional.HEADER.unpack_from(rom, layout.headers + 32 * (slot - 1))
        base, rel, length, data, bss = header[:5]
        pos = layout.data + rel
        old = us.get_overlay_header(slot)
        original = OVERLAY_DATA_BASE + old.rom_offset
        payload = rom[pos:pos + length + data]
        variant = slot in VARIANTS[region]
        if not variant and ((length, data, bss) != (old.text_size, old.data_size, old.bss_size) or
                            payload != us.rom[original:original + length + data]):
            skipped[key] = "Unreviewed regional payload difference"
            continue
        sizes = object_sizes(elf)
        require(base == 0 and sizes[".text"] == length and sizes[".bss"] == bss and
                sizes[".data"] + sizes[".rodata"] == data, f"Wrong section sizes for {slot}")
        info = records(slot, us, rom, layout, names, header, sizes, variant)
        sections = {}
        cursor = pos
        for kind, size in sizes.items():
            if size:
                sections[kind] = [cursor, size, digest(rom[cursor:cursor + size]) if kind != ".bss" else None]
                if kind != ".bss":
                    cursor += size
        accepted[key] = dict(sections=sections, functions=object_functions(elf), **info)
    check_imports((item for entry in accepted.values() for item in entry["imports"]), region)
    check_squad_callbacks(accepted)
    return dict(region=region, units=accepted, skipped=skipped)


def check_plan(region, meta):
    check_squad_callbacks(meta["units"])
    require(meta["region"] == region and units.fingerprint(meta) == PINS[region],
            f"Unreviewed {region} overlay plan. Check placements, symbols and RunLink records.")


def verify_object(folder, key, entry, elf):
    sizes = {k: v[1] for k, v in entry["sections"].items()}
    require(sizes == {k: v for k, v in object_sizes(elf).items() if v},
            f"Changed object sizes for overlay {key}")
    require(object_functions(elf) == entry["functions"], f"Changed function map for overlay {key}")
    path = folder / f"o{key}.o"
    start = entry["sections"][".text"][0]
    if key == "19":
        # The pause menu imports its own BSS export through the loader.
        # A byte check alone cannot distinguish same-sized BSS globals.
        symbols = elf.get_section_by_name(".symtab").get_symbol_by_name("pausePlayer") or []
        require(len(symbols) == 1 and symbols[0]["st_size"] == 4 and
                symbols[0]["st_info"]["bind"] == "STB_GLOBAL" and
                symbols[0]["st_shndx"] == elf.get_section_index(".bss"),
                "Missing pausePlayer BSS export")
        offset = entry["sections"][".bss"][0] - start + symbols[0]["st_value"]
        targets = [item[3] for item in entry["imports"] if item[4] == "pausePlayer"]
        require(targets == [(19 << 20) + offset] * 2, "Unexpected pausePlayer target")
    tables = {kind[1:]: (pos - start, pos - start + n)
              for kind, (pos, n, _) in entry["sections"].items() if kind in (".data", ".rodata")}
    actual = runlink.object_bindings(path, [(0, sizes[".text"])], 0, True, tables)
    runlink.compare(source(key), entry["bindings"], actual)
    # R_MIPS_26 carries an in-place addend. Check it with the object symbol's
    # section offset before relying on the linker for the final byte check.
    rel = elf.get_section_by_name(".rel.text")
    jumps = []
    if rel:
        symbols = elf.get_section(rel["sh_link"])
        text = elf.get_section_by_name(".text").data()
        for item in rel.iter_relocations():
            sym = symbols.get_symbol(item["r_info_sym"])
            offset = item["r_offset"]
            require(offset < len(text), f"Out-of-range relocation for overlay {key}")
            if item["r_info_type"] == 4 and sym["st_shndx"] == elf.get_section_index(".text"):
                jumps.append([offset, sym["st_value"] + jump_target(text, offset)])
    require(sorted(jumps) == entry["jumps"], f"Wrong local jump target in overlay {key}")


def aliases(meta):
    imports = {name for entry in meta["units"].values() for _, _, name in entry["bindings"]
               if name.startswith("rl_")}
    return "\n".join(f"{name} = 0;" for name in sorted(imports))


def section_name(key, kind):
    return f".overlay_{key}" + ("" if kind == ".text" else "_" + kind[1:])


def section_lines(folder, key, entry):
    # RunLink resolves each IDO input section relative to its own zero base.
    for kind, (pos, size, _) in entry["sections"].items():
        name = section_name(key, kind)
        load = " (NOLOAD)" if kind == ".bss" else ""
        yield f"{name} 0{load} : AT({pos:#x}) {{ {folder}/o{key}.o({kind}) }}"
        yield f'ASSERT(SIZEOF({name}) == {size:#x}, "Changed {name} extent")'


def verify_map(folder, meta, files):
    linkmap = Path(files["map"]).read_text()
    actual = re.findall(r"^ (\.\w+)\s+(0x\w+)\s+(0x\w+) (\S+\.o)$", linkmap, re.M)
    spans = sorted((path, kind, int(a, 16), int(n, 16)) for kind, a, n, path in actual
                   if kind in KINDS and Path(path).parent == folder / "overlays" and int(n, 16))
    wanted = sorted((str(folder / f"overlays/o{key}.o"), kind, 0, desc[1])
                    for key, entry in meta["units"].items() for kind, desc in entry["sections"].items())
    require(spans == wanted, "Wrong overlay input sections in linked map")


def source_link(folder, meta, objects):
    stage = folder / "overlays"
    lines = [aliases(meta), "SECTIONS {"]
    for key, entry in meta["units"].items():
        verify_object(stage, key, entry, objects[key])
        lines.extend(section_lines(stage, key, entry))
    lines.append("/DISCARD/ : { *(*) }\n}")
    (stage / "source.ld").write_text("\n".join(lines))
    units.run(stage, "mips-linux-gnu-ld", "-N", "-T", "source.ld", "-Map", "source.map",
              "-o", "source.elf", cwd=stage)
    verify_map(folder, meta, {"map": stage / "source.map"})
    elf = ELFFile(BytesIO((stage / "source.elf").read_bytes()))
    for key, entry in meta["units"].items():
        for kind, (_, size, expected) in entry["sections"].items():
            name = section_name(key, kind)
            sec = elf.get_section_by_name(name)
            require(sec and sec["sh_addr"] == 0 and sec["sh_size"] == size, f"Displaced {name}")
            if kind != ".bss":
                require(digest(sec.data()) == expected, f"Source mismatch {name}")


def prepare(region, folder, rom, us):
    objects = compile_objects(region, folder / "overlays", CANDIDATES, rom=rom)
    meta = reference(region, objects, rom, us)
    check_plan(region, meta)
    check_vi_resident(folder, meta)
    check_camera_resident(folder, meta)
    check_score_resident(folder, meta)
    check_timer_resident(folder, meta)
    check_japanese_globals(folder, meta)
    source_link(folder, meta, objects)
    return meta


def attribute(rows, meta):
    check_plan(meta["region"], meta)
    result = [dict(r) for r in rows]
    for key, entry in meta["units"].items():
        start, size, _ = entry["sections"][".text"]
        cursor = 0
        for row in result:
            if row["module"] == ".overlay_" + key:
                require(row["state"] == "fallback" and row["rom"] == start + cursor and
                        row["address"] == (int(key) << 20) + cursor, f"Wrong overlay {key} range")
                row.update(state="C", source=source(key), name=entry["functions"].get(str(cursor), row["name"]))
                cursor += row["size"]
        require(cursor == size, f"Missing overlay {key} ranges")
    return result


def replacement_script(folder, ref, meta, script=None):
    region = ref["region"]
    check_plan(region, meta)
    stage = folder / "overlays"
    work = Path(ref["work"])
    text = Path(script or work / f"ver/jfg.{region}.ld").read_text()
    for key, entry in meta["units"].items():
        name = f"overlay_{key}"
        marker = f"{name}_ROM_START = __romPos;"
        end_marker = f"{name}_VRAM_END = .;"
        start = text.index(marker) + len(marker)
        end = text.index(end_marker, start)
        pos = entry["sections"][".text"][0]
        lines = [f'ASSERT(__romPos == {pos:#x}, "Displaced {name}")']
        lines.extend(section_lines(stage, key, entry))
        size = sum(v[1] for k, v in entry["sections"].items() if k != ".bss")
        records_size = entry["primary"] + entry["secondary"]
        if records_size:
            obj = f"build_{region}/assets_{region}/overlays_{region}/o{key}/{name}_reloc.bin.o"
            lines.append(f".{name}_reloc 0 : AT({pos + size:#x}) {{ {obj}(.data) }}")
            lines.append(f'ASSERT(SIZEOF(.{name}_reloc) == {records_size}, "Relocation extent")')
        lines.append(f"__romPos += {size + records_size:#x};")
        lines.append(f"{name}_ROM_END = __romPos;")
        text = text[:start] + "\n    " + "\n    ".join(lines) + "\n    " + text[end:]
    # Splat also symbolizes data words in unrelated fallback units with
    # synthetic overlay labels. Preserve their original values for that
    # assembly only. No such alias participates in the source-only link.
    baseline = ELFFile(BytesIO(Path(ref["elf"]).read_bytes()))
    replaced = {baseline.get_section_index(".overlay_" + key) for key in meta["units"]}
    for sym in baseline.get_section_by_name(".symtab").iter_symbols():
        if (sym["st_shndx"] in replaced and sym["st_info"]["bind"] == "STB_GLOBAL" and
                re.fullmatch(r"(?:func|D)_overlay_\w+", sym.name)):
            text += f"\nPROVIDE({sym.name} = {sym['st_value']:#x});"
    if script is not None and region == "pal" and any(str(n) in meta["units"] for n in PAL_VI_SITES):
        for name, address, raw in PAL_VI.values():
            text += (f'\nASSERT(resident_{name} == {address:#x} && resident_{name} == '
                     f'main_BSS_START + {raw & 0xFFFFF:#x}, "Wrong PAL VI address {name}")')
    if script is not None and region == "jpn" and any(str(n) in meta["units"] for n in JPN_GLOBAL_SITES):
        for name, address, raw in JPN_GLOBALS.values():
            text += (f'\nASSERT(resident_{name} == {address:#x} && resident_{name} == '
                     f'{JPN_BASES[raw >> 20][0]} + {raw & 0xFFFFF:#x}, "Wrong Japanese address {name}")')
    path = stage / "combined.ld"
    path.write_text(text + "\n" + aliases(meta) + "\n")
    return path
