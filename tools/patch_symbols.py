#!/usr/bin/env python3

import hashlib
import json
import sys
import struct
from elftools.elf.elffile import ELFFile
from pathlib import Path
from io import BytesIO

def patch_symbols(input_path, output_path, old_names, new_name=None, *, record=False, verbose=True):
    """Redirect undefined RunLink imports while retaining their per-site identities."""
    with open(input_path, "rb") as f:
        data = bytearray(f.read())
    elf = ELFFile(BytesIO(data))
    if elf.elfclass != 32 or elf.little_endian or elf["e_machine"] != "EM_MIPS" or elf["e_type"] != "ET_REL":
        raise ValueError("Expected a big-endian MIPS ELF32 relocatable object")
    symtab = elf.get_section_by_name(".symtab")
    if symtab is None:
        raise ValueError("Missing symbol table")
    string_index = symtab["sh_link"]
    strings = elf.get_section(string_index)
    if strings["sh_type"] != "SHT_STRTAB":
        raise ValueError("Invalid symbol string table")
    names = set(old_names)
    original_names = {}
    offsets = {}
    text = bytearray(strings.data())
    for index, symbol in enumerate(symtab.iter_symbols()):
        old = symbol.name
        if old not in names or symbol["st_shndx"] != "SHN_UNDEF":
            continue
        # RunLink installs code targets into calls and callback slots. The only
        # resident HI16/LO16 overlay data import is the Skips array in module 2.
        replacement = new_name or ("gUnresolvedSymbolAddr" if old == "Skips" else "TrapDanglingJump")
        original_names[index] = old
        if verbose:
            print(f"Patching index {index}: {old} -> {replacement}")
        if replacement not in offsets:
            offsets[replacement] = len(text)
            text.extend(replacement.encode("ascii") + b"\0")
        # Change only st_name. Existing string offsets remain valid.
        pos = symtab["sh_offset"] + index * symtab["sh_entsize"]
        struct.pack_into(">I", data, pos, offsets[replacement])
    if original_names:
        # Point the string table at one extended copy, also for mixed imports.
        header = elf["e_shoff"] + string_index * elf["e_shentsize"]
        struct.pack_into(">II", data, header + 0x10, len(data), len(text))
        data.extend(text)

    with open(output_path, "wb") as f:
        f.write(data)
    if record:
        proof = Path(str(output_path) + ".traps.json")
        if original_names:
            proof.write_text(json.dumps({"sha256": hashlib.sha256(data).hexdigest(), "names": original_names}))
        else:
            proof.unlink(missing_ok=True)


def read_symbol_names(function_list_path):
    with open(function_list_path, "r") as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            yield line


if __name__ == "__main__":
    record = sys.argv[1:2] == ["--record"]
    if record:
        del sys.argv[1]
    if len(sys.argv) != 4:
        print(f"Usage: {sys.argv[0]} ver/symbols/overlay_funcs_to_trap.txt input.o output.o")
        sys.exit(1)

    # Pre-collect symbols to process once
    functions = list(read_symbol_names(sys.argv[1]))
    patch_symbols(sys.argv[2], sys.argv[3], functions, record=record)
