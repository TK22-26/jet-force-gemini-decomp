"""Verify named resident calls before the regional dispatcher hides the target."""
import json
import struct
from io import BytesIO

from elftools.elf.elffile import ELFFile

from regional import HEADER, RSP_SIZE, digest, profile, require
from runlink import BASE_ADDRESS, MAIN_RELOC_TABLE, OVERLAY_ROM_TABLE, compare, object_bindings

# Each digest binds all 513 [resident address, import name, module, offset] rows.
DELTA = 0x80000400 - 0x1000
PINS = {
    "pal": "36503d2d073e46bd87deb13569da2201d41cad1c7a5a10a1211de48897021b50",
    "jpn": "9e631592f61e8c21fff06b9a7ee184702fd0d603fa7ba10306a3acdf735ccc49",
}


def word(data, offset):
    return struct.unpack_from(">I", data, offset)[0]


def validate(region, calls):
    require(digest(json.dumps(calls, separators=(",", ":")).encode()) == PINS[region],
            f"Unreviewed {region} resident call table")


# Four text relocations and three data pointers. The release tables use
# different bases. Their byte offsets must never be interpreted interchangeably.
# First HI16 site, first callback site, unresolved address and dispatcher.
NONCALL_LAYOUTS = {
    "pal": (0x80075EC0, 0x800A709C, 0x800FE534, 0x800546C0),
    "jpn": (0x80075B90, 0x800A6D2C, 0x800FE9F4, 0x800543F0),
}
TEXTURES = (
    ("GenerateSpitTexture", 151, 0x9BC),
    ("GenerateFireTexture", 143, 0x2520),
    ("GenerateTorchFireTex", 65, 0),
)
SKIPS = ("Skips", 2, 0x3FE8)


def noncalls(region):
    """Map each ordinal to US index, record type, regional address and target."""
    hi, data, _, _ = NONCALL_LAYOUTS[region]
    records = {
        474: (1748, 0x50, hi, SKIPS),
        475: (1748, 0x60, hi + 12, SKIPS),
        476: (1748, 0x50, hi + 0x2B4, SKIPS),
        477: (1748, 0x60, hi + 0x2B8, SKIPS),
    }
    for i, texture in enumerate(TEXTURES):
        records[517 + i] = (1775 + i, 0x23, data + 4 * i, texture)
    return records


def validate_noncall(region, rom, i, old_index, old_target, record, target, name):
    layout = profile(region)
    ordinal = noncalls(region).get(i)
    require(ordinal is not None, f"Unexpected non-call record {i}")
    symbol, tag, site, expected = ordinal
    _, _, unresolved, dispatcher = NONCALL_LAYOUTS[region]
    base = layout.cpu_end + RSP_SIZE + DELTA if tag == 0x23 else BASE_ADDRESS
    require(old_index == symbol and record & 255 == tag and base + (record >> 8) == site,
            f"Wrong non-call site at {i}")
    require(old_target == target and (name, target >> 20, target & 0xFFFFF) == expected,
            f"Wrong non-call target at {i}")
    require(rom.find(name.encode("ascii") + b"\0", layout.names) >= 0, f"Missing regional symbol {name}")
    header = HEADER.unpack_from(rom, layout.headers + (expected[1] - 1) * HEADER.size)
    value = word(rom, site - DELTA)
    if tag == 0x23:
        require(expected[2] < header[2] and value == dispatcher, f"Wrong callback word at {site:#x}")
    else:
        local = expected[2] - header[2] - header[3]
        require(local == 0x3798 and local + 0x1000 <= header[4], "Invalid Skips BSS range")
        # LUI with a signed ADDIU low half needs the high half rounded up.
        immediate = (unresolved + 0x8000) >> 16 if tag == 0x50 else unresolved & 0xFFFF
        require(value >> 26 == (15 if tag == 0x50 else 9) and value & 0xFFFF == immediate,
                f"Wrong Skips address load at {site:#x}")


def verify_skips(elf, sections):
    """The release target is relative to the whole overlay, not just BSS."""
    symbols = elf.get_section_by_name(".symtab").get_symbol_by_name("Skips")
    bss = elf.get_section_index(".bss")
    require(len(symbols or []) == 1 and bss is not None and symbols[0]["st_shndx"] == bss,
            "Missing Skips BSS definition")
    start, size, _ = sections[".bss"]
    offset = symbols[0]["st_value"]
    require(start - sections[".text"][0] + offset == SKIPS[2] and offset + 0x1000 <= size,
            "Wrong Skips BSS offset")


def table(region, rom, reference):
    """Match the release table indices, module IDs and original regional sites."""
    layout = profile(region)
    us = reference.rom
    base = MAIN_RELOC_TABLE
    count = word(rom, layout.reloc)
    require(count == word(us, base) == 520, "Unexpected resident relocation count")
    calls = []
    sites = set()
    for i in range(count):
        old_index, old_record = struct.unpack_from(">II", us, base + 4 + 8 * i)
        index, record = struct.unpack_from(">II", rom, layout.reloc + 4 + 8 * i)
        require(index == old_index + {"pal": 1, "jpn": 2}[region] and
                (record & 255) == (old_record & 255), f"Resident record mismatch at {i}")
        old_target = word(us, OVERLAY_ROM_TABLE + old_index * 4)
        target = word(rom, layout.refs + index * 4)
        module, offset = target >> 20, target & 0xFFFFF
        require(module == old_target >> 20, f"Changed resident module at {i}")
        name = reference.get_symbol_name(old_index)
        if record & 255 != 0x40:
            validate_noncall(region, rom, i, old_index, old_target, record, target, name)
            continue
        require(rom.find(name.encode("ascii") + b"\0", layout.names) >= 0,
                f"Missing regional symbol {name}")
        site = BASE_ADDRESS + (record >> 8)
        require(site not in sites and not site % 4 and
                word(rom, site - DELTA) >> 26 == 3, f"Invalid call at {site:#x}")
        sites.add(site)
        # __osRdbSend uses the same non-overlay table sentinel on all three releases.
        if name == "__osRdbSend":
            require(target == old_target == 0xD6600000, "Changed debugger entry")
        else:
            require(1 <= module <= 157, f"Invalid module for {name}")
            header = HEADER.unpack_from(rom, layout.headers + (module - 1) * HEADER.size)
            require(offset % 4 == 0 and offset < header[2], f"Invalid target for {name}")
        calls.append([site, name, module, offset])
    validate(region, calls)
    return calls


def verify_data_targets(folder, resident, overlays):
    """Check imports inside placed data against both fresh source links."""
    from region_overlays import section_name

    region = resident["region"]
    bases = {0xFFD: profile(region).cpu_end + RSP_SIZE + DELTA,
             0xFFF: {"pal": 0x800B0E30, "jpn": 0x800B0A60}[region]}
    units = overlays["units"]
    targets = {(raw, name) for unit in units.values()
               for _, _, _, raw, name, _ in unit["imports"]}
    main, local = set(), set()
    for raw, name in targets:
        module, offset = raw >> 20, raw & 0xFFFFF
        if module in bases:
            # Unplaced resident data has no source definition to verify.
            address = bases[module] + offset
            for unit, parts in resident["sections"].items():
                for kind, (start, size) in parts.items():
                    if start <= address < start + size:
                        main.add((name, f".{unit}{kind}", address))
        elif str(module) in units:
            # The loader counts from text, but the ELF starts each section at zero.
            parts = units[str(module)]["sections"]
            address = parts[".text"][0] + offset
            for kind, (start, size, _) in parts.items():
                if kind != ".text" and start <= address < start + size:
                    local.add((name, section_name(module, kind), address - start))

    for path, expected in (("resident.elf", main), ("overlays/source.elf", local)):
        if not expected:
            continue
        elf = ELFFile(BytesIO((folder / path).read_bytes()))
        table = elf.get_section_by_name(".symtab")
        for name, section, value in sorted(expected):
            index = elf.get_section_index(section)
            exports = [s for s in table.get_symbol_by_name(name) or []
                       if s["st_info"]["bind"] in ("STB_GLOBAL", "STB_WEAK")]
            require(index is not None and len(exports) == 1 and exports[0]["st_shndx"] == index
                    and exports[0]["st_value"] == value,
                    f"Wrong {region} data destination for {name} in {section} at {value:#x}")
    return len(main), len(local)


def verify(folder, resident, overlays, calls):
    """Check actual unpatched names, and known destinations in recovered overlays."""
    region = resident["region"]
    validate(region, calls)
    destinations = 0
    for _, name, module, offset in calls:
        unit = overlays["units"].get(str(module))
        if unit is not None:
            require(unit["functions"].get(str(offset)) == name,
                    f"Wrong {region} overlay destination for {name}")
            destinations += 1
    if "2" in overlays["units"]:
        with (folder / "overlays/o2.o").open("rb") as f:
            verify_skips(ELFFile(f), overlays["units"]["2"]["sections"])
    for name, module, offset in TEXTURES:
        unit = overlays["units"].get(str(module))
        if unit is not None:
            require(unit["functions"].get(str(offset)) == name, f"Wrong {region} callback target {name}")
    checked = 0
    extra = 0
    for unit, parts in resident["sections"].items():
        start, size = parts[".text"]
        end = start + size
        expected = [[addr - start, 4, name] for addr, name, _, _ in calls if start <= addr < end]
        call_count = len(expected)
        tables = {}
        if ".data" in parts:
            data, length = parts[".data"]
            tables["data"] = (data, data + length)
        deps = resident["dependencies"][unit]
        for _, tag, site, (name, _, _) in noncalls(region).values():
            if tag == 0x23:
                if not (".data" in parts and data <= site < data + length):
                    continue
            elif not start <= site < end:
                continue
            expected.append([site - start, tag >> 4, name])
            extra += 1
        addresses = deps.get("TrapDanglingJump", [])
        for offset, kind, _ in expected:
            if kind in (5, 6):
                require(start + offset in deps.get("gUnresolvedSymbolAddr", []),
                        f"Wrong {region} Skips relocation sites in {unit}")
            else:
                require(start + offset in addresses, f"Wrong {region} dispatcher call sites in {unit}")
        if addresses or expected or deps.get("gUnresolvedSymbolAddr"):
            actual = object_bindings(folder / f"{unit}.o", [(start, end)], start, False, tables)
            compare(f"{region} {unit}", sorted(expected), actual)
            checked += call_count
    verify_data_targets(folder, resident, overlays)
    print(f"RunLink checked {checked} resident calls, {extra} non-call sites and "
          f"{destinations} overlay call destinations for {region}.")
