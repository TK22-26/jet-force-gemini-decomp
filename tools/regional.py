"""Split the PAL and Japanese cartridges and link their resident and overlay objects."""
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from io import BytesIO
from pathlib import Path
from typing import NamedTuple

import yaml
from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parents[1]
REGIONS = ROOT / "build/regions"
RSP_SIZE = 0x2C50
HEADER = struct.Struct(">iiiiiHHii")
US_SHA256 = "159dde164c475976a3e527fbb20978431d4765f2c63019b3530c3aa8772595aa"


class Layout(NamedTuple):
    cpu_end: int
    reloc: int
    refs: int
    headers: int
    data: int
    symbols: int
    names: int
    rom_sha256: str
    cpu_sha256: str


# Table offsets use the original linker format. CPU hashes commit to the same
# five sorted range fields in validate_rows, including alignment bytes.
LAYOUTS = {
    "pal": Layout(0x9E880, 0x1EC7CF0, 0x1EC8D40, 0x1ECB260, 0x1ECC600, 0x1FE5660, 0x1FE81C0,
                  "0e8dce17d1df452787341e6f137d987048b6ba94459dfdfc1da815e332542d71",
                  "0e86deadc9b4c73ecb869335a3c22194903083647e0c7c053581e37dcd137f26"),
    "jpn": Layout(0x9E4D0, 0x1EC65F0, 0x1EC7640, 0x1EC9B60, 0x1ECAF00, 0x1FE23A0, 0x1FE4F00,
                  "7c62e7fe10747fa038b6854a7db8412d9152c33d75a0ba90b8a208f0ca5c1e07",
                  "e953a8f2bcc7b620375127e14ab8070cce672c6854b3bf1091a1c52c8496d78e"),
}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def profile(region):
    require(region in LAYOUTS, f"Unknown region {region!r}. Expected pal or jpn.")
    return LAYOUTS[region]


def read_rom(region):
    expected = US_SHA256 if region == "us" else profile(region).rom_sha256
    path = ROOT / f"baseroms/baserom.{region}.z64"
    rom = path.read_bytes()
    require(len(rom) == 0x2000000 and digest(rom) == expected,
            f"Expected retail {region} 32 MiB big-endian image at {path}")
    return rom


def verify_image(original, rebuilt):
    if original != rebuilt:
        offset = next((i for i, (a, b) in enumerate(zip(original, rebuilt)) if a != b),
                      min(len(original), len(rebuilt)))
        raise ValueError(f"Rebuilt cartridge differs at ROM 0x{offset:X} (length {len(rebuilt)})")


def validate_rows(region, rows):
    layout = sorted((r["module"], r["address"], r["rom"], r["size"], r["sha256"]) for r in rows)
    require(digest(json.dumps(layout, separators=(",", ":")).encode()) == profile(region).cpu_sha256,
            f"{region} CPU ranges changed. Reconcile boundaries, aliases and missing ranges.")


def binary(name, start):
    return dict(name=name, type="bin", start=start)


def overlay_segments(region, rom):
    """Check both relocation streams and each text/data extent before extraction."""
    layout = profile(region)
    segments, modules, empty = [], {}, []
    previous = layout.data
    table = rom[layout.headers:layout.data]
    require(len(table) == 157 * HEADER.size, "Incomplete overlay table")
    for slot, row in enumerate(HEADER.iter_unpack(table), 1):
        base, offset, text, data, bss, primary, secondary, init, resume = row
        if not text and not data:
            require(not primary and not secondary, f"Empty overlay {slot} has relocations")
            empty.append(slot)
            continue
        start = layout.data + offset
        end = start + text + data + primary + secondary
        require(start >= previous and start % 8 == 0 and text > 0 and text % 4 == 0
                and data >= 0 and data % 4 == 0 and bss >= 0 and end <= layout.symbols
                and primary % 8 == secondary % 8 == 0, f"Invalid extent for overlay {slot}")
        for entry in (init, resume):
            require(entry == -1 or (0 <= entry < text and entry % 4 == 0),
                    f"Invalid entry point for overlay {slot}")
        if start > previous:
            segments.append(binary(f"gap_{slot}", previous))
        name = f"overlay_{slot}"
        # As in the inherited Japan config, give zero-based overlays distinct
        # linker addresses. These synthetic addresses are not runtime pointers.
        vram = base or (slot << 20)
        modules["." + name] = (start, vram, text)
        subs = [[start, "asm", name]]
        if data:
            subs.append([start + text, "data", name])
        if primary + secondary:
            subs.append([start + text + data, "bin", name + "_reloc"])
        segments.append(dict(name=name, type="code", start=start, vram=vram, bss_size=bss,
                             align=8, dir=f"overlays_{region}/o{slot}", exclusive_ram_id=name,
                             symbol_name_format="$SEG_$VRAM_$ROM", subsegments=subs))
        previous = end
    require(empty == [21, 56], f"Unexpected empty overlay slots {empty}")
    if previous < layout.symbols:
        segments.append(binary("gap_tail", previous))
    return segments, modules


def configuration(region, rom):
    layout = profile(region)
    spec = ROOT / f"ver/splat/jfg.{region}.yaml"
    config = yaml.safe_load(spec.read_text())
    require(config["sha1"] == hashlib.sha1(rom).hexdigest(), f"Wrong revision in {spec}")
    segments = config["segments"][:4]
    require([s["name"] for s in segments] == ["header", "boot", "entry", "main"],
            "Unexpected resident segment layout")
    main = segments[-1]["subsegments"]
    for sub in main:
        if isinstance(sub, list) and sub[1] == "c":
            sub[1] = "asm"
    # Audio, boot and graphics RSP text form one contiguous non-CPU extent.
    start = layout.cpu_end
    index = main.index([start, "bin"])
    if region == "pal":
        main[index:index + 2] = [[start, "textbin", "rsp"], [start + RSP_SIZE, "data"]]
        segments.append(binary("assets", 0xB1A30))
    else:
        main[index:index + 2] = [[start, "textbin", "rsp"]]
        segments.extend(config["segments"][4:6])
    require(main[index + 1][0] == start + RSP_SIZE, "RSP/data boundary changed")
    segments.extend([binary("mainRelocTable", layout.reloc), binary("overlayRomTable", layout.refs),
                     binary("overlayTable", layout.headers)])
    overlays, modules = overlay_segments(region, rom)
    segments.extend(overlays)
    segments.extend([binary("symbolsTable_offsets", layout.symbols),
                     binary("symbolsTable_symbol_names", layout.names), [len(rom)]])
    config["segments"] = segments
    return config, {".entry": (0x1000, 0x80000400, 0x50),
                    ".main": (0x1050, 0x80000450, start - 0x1050), **modules}


def stage_symbols(region, work):
    directory = work / "ver/symbols"
    directory.mkdir()
    symbols = directory / f"symbol_addrs.{region}.txt"
    # Hardware registers and OS boot words are outside the ROM segments.
    text = re.sub(r"(?m)^([A-Za-z_0-9]+ = 0x(?:A4[0-9A-F]{6}|8000030[08C]);)$",
                  r"\1 // absolute:True", (ROOT / "ver/symbols" / symbols.name).read_text())
    shared = (ROOT / "ver/symbols/undefined_syms.txt").read_text().splitlines(True)
    if region == "jpn":
        # The inherited alias points at overlay 1, not the names table.
        text = text.replace("symbol_names = 0x1ECAF00;", "")
        shared.append("\nROM_BASE = 0x80000308;\nRESET = 0x8000030C;\n")
    else:
        # The basic PAL spec lacks a separate asset LUT. These five unused
        # shared aliases need no definitions in the generated baseline.
        aliases = re.compile(r"overlay_1_ROM_START|assets_lut_ROM_(START|END)|"
                             r"symbolsTable_(offsets|symbol_names)_ROM_START")
        shared = [line for line in shared if not aliases.search(line)]
    symbols.write_text(text)
    (directory / f"overlays.{region}.txt").touch()
    (directory / "undefined_syms.txt").write_text("".join(shared))


def command(work, *args):
    result = subprocess.run(args, cwd=work, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            env=dict(os.environ, TMPDIR=str(work), PYTHONDONTWRITEBYTECODE="1"))
    if result.returncode:
        detail = result.stdout.decode(errors="replace").strip()[-3000:]
        raise ValueError(f"{args[0]} failed ({result.returncode})\n{detail}")


def inputs(region, work):
    script = work / f"ver/jfg.{region}.ld"
    objects = sorted(set(re.findall(r"^\s*(build_\w+/[^\s(]+\.o)\(", script.read_text(), re.M)))
    require(objects, f"No input objects in {script}")
    for obj in objects:
        src = Path(obj).relative_to(f"build_{region}").with_suffix("")
        require(".." not in src.parts and src.suffix in (".s", ".bin"), f"Unexpected input {obj}")
        yield Path(obj), src


def extract(region, work, rom, config):
    spec = Path(f"ver/splat/jfg.{region}.yaml")
    (work / spec.parent).mkdir(parents=True)
    (work / spec).write_text(yaml.safe_dump(config, sort_keys=False))
    (work / "baseroms").mkdir()
    (work / f"baseroms/baserom.{region}.z64").write_bytes(rom)
    stage_symbols(region, work)
    command(work, sys.executable, "-m", "splat", "split", spec)

    def assemble(pair):
        obj, src = pair
        (work / obj.parent).mkdir(parents=True, exist_ok=True)
        if src.suffix == ".s":
            command(work, "mips-linux-gnu-as", "-march=vr4300", "-32", "-G0",
                    "-I", ROOT / "include", "-o", obj, src)
        else:
            command(work, "mips-linux-gnu-ld", "-r", "-b", "binary", "-o", obj, src)

    with ThreadPoolExecutor(8) as pool:
        list(pool.map(assemble, inputs(region, work)))


def outputs(work, target):
    prefix = work / target
    return {key: str(prefix) + ext for key, ext in
            (("image", ".z64"), ("elf", ".elf"), ("map", ".map"))}


def verify_link(rom, modules, files):
    """Verify placements and all CPU bytes, independent of function symbol names."""
    verify_image(rom, Path(files["image"]).read_bytes())
    elf = ELFFile(BytesIO(Path(files["elf"]).read_bytes()))
    text = Path(files["map"]).read_text()
    placed = re.findall(r"^(\.(?:main|entry|overlay_\d+))\s+(0x\w+)\s+0x\w+ load address (0x\w+)",
                        text, re.M)
    expected = sorted((name, addr, pos) for name, (pos, addr, _) in modules.items())
    actual = sorted((name, int(addr, 16), int(pos, 16)) for name, addr, pos in placed)
    require(actual == expected, "Missing, duplicate or displaced CPU module in linker map")
    for name, (pos, addr, size) in modules.items():
        section = elf.get_section_by_name(name)
        require(section is not None and section["sh_addr"] == addr and
                section.data()[:size] == rom[pos:pos + size], f"Linked CPU mismatch in {name}")
    return elf, text


def link(region, work, rom, modules, *, script=None, target=None, zero_based=()):
    """Link from the split layout and compare every byte with the regional cartridge."""
    modules = dict(modules)
    work = Path(work).resolve()
    require(work.is_relative_to((REGIONS / region).resolve()), "Use the isolated regional tree")
    baseline = work / f"build_{region}/jfg.{region}"
    prefix = (work / (target or baseline)).resolve()
    require(prefix.is_relative_to((REGIONS / region).resolve()), "Target outside regional tree")
    require(script is None or prefix != baseline, "Provide a distinct target for a replacement script")
    prefix.parent.mkdir(parents=True, exist_ok=True)
    files = outputs(work, prefix)
    aliases = ["undefined_syms", f"undefined_funcs_auto.{region}", f"undefined_syms_auto.{region}"]
    args = [arg for name in aliases for arg in ("-T", f"ver/symbols/{name}.txt")]
    command(work, "mips-linux-gnu-ld", "-T", script or f"ver/jfg.{region}.ld", *args,
            "-Map", files["map"], "-o", files["elf"])
    command(work, "mips-linux-gnu-objcopy", "-O", "binary", "--pad-to=0x2000000",
            "--gap-fill=0xFF", files["elf"], files["image"])
    # RunLink applies section bases at load time. C replacements link at
    # zero when authorized by a zero-base overlay header. The extracted
    # reference retains unique synthetic VMAs for symbol discovery.
    for slot in zero_based:
        module = f".overlay_{slot}"
        require(module in modules and script is not None, f"Unexpected overlay {slot}")
        header = profile(region).headers + (int(slot) - 1) * HEADER.size
        require(HEADER.unpack_from(rom, header)[0] == 0, f"Fixed-base overlay {slot}")
        pos, _, length = modules[module]
        modules[module] = (pos, 0, length)
    elf, linkmap = verify_link(rom, modules, files)
    return files, elf, linkmap


def inventory(region, rom, modules, elf, linkmap):
    """Partition CPU text by linked function starts, retaining all alignment."""
    sections = {i: s.name for i, s in enumerate(elf.iter_sections()) if s.name in modules}
    functions = {key: [] for key in modules}
    for sym in elf.get_section_by_name(".symtab").iter_symbols():
        module = sections.get(sym["st_shndx"])
        if module and sym["st_info"]["type"] == "STT_FUNC":
            _, addr, size = modules[module]
            if addr <= sym["st_value"] < addr + size:
                functions[module].append((sym["st_value"], sym["st_size"], sym.name))

    sources = []
    for start, size, obj in re.findall(r"^ \.text\s+(0x\w+)\s+(0x\w+) (\S+\.o)$", linkmap, re.M):
        if int(size, 16):
            source = Path(obj).relative_to(f"build_{region}").with_suffix("")
            require(source.suffix == ".s" and ".." not in source.parts, f"Unexpected input {obj}")
            sources.append((int(start, 16), int(size, 16), str(source)))

    rows = []
    for module, (pos, addr, length) in modules.items():
        funcs = sorted(functions[module])
        require(funcs and funcs[0][0] == addr, f"Missing function at start of {module}")
        following = funcs[1:] + [(addr + length, 0, "")]
        for (a, n, name), (b, _, _) in zip(funcs, following):
            require(a < b and a + n <= b, f"Overlapping symbol {module}/{name}")
            offset = pos + a - addr
            code = rom[offset:offset + b - a]
            if n < len(code):
                require(not any(code[n:]), f"Unclassified nonzero text after {module}/{name}")
            matches = [src for x, z, src in sources if x <= a < x + z]
            require(len(matches) == 1, f"Ambiguous input for {module}/{name}")
            rows.append(dict(module=".main" if module == ".entry" else module,
                             address=a, rom=offset, size=len(code), name=name,
                             source=matches[0], state="fallback", sha256=digest(code)))
    validate_rows(region, rows)
    return rows


def reference(region, work, rom):
    config, modules = configuration(region, rom)
    extract(region, work, rom, config)
    files, elf, linkmap = link(region, work, rom, modules)
    rows = inventory(region, rom, modules, elf, linkmap)
    return dict(region=region, work=work, rows=rows, modules=modules, **files)
