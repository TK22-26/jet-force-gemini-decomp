"""Regional assembly placements in .text, .data, .rodata and .bss order."""
from pathlib import Path

import patchmips3
from regional import ROOT, digest, require

INPUTS = {
    # path: (PAL, Japan)
    "libultra/src/libc/bcmp.s": ((0x8009acd0,), (0x8009a920,)),
    "libultra/src/libc/bcopy.s": ((0x80099bc0,), (0x80099810,)),
    "libultra/src/libc/bzero.s": ((0x800985d0,), (0x80098220,)),
    "libultra/src/os/exceptasm.s": ((0x80075250, 0x800a7700, 0x800af230), (0x80074f20, 0x800a7390, 0x800aee50)),
    "libultra/src/os/getcause.s": ((0x8009b330,), (0x8009af80,)),
    "libultra/src/os/getcount.s": ((0x80096b30,), (0x80096780,)),
    "libultra/src/os/getsr.s": ((0x8009b1c0,), (0x8009ae10,)),
    "libultra/src/os/interrupt.s": ((0x80099fb0,), (0x80099c00,)),
    "libultra/src/os/invaldcache.s": ((0x80098520,), (0x80098170,)),
    "libultra/src/os/invalicache.s": ((0x80098340,), (0x80097f90,)),
    "libultra/src/os/maptlbrdb.s": ((0x8009b2d0,), (0x8009af20,)),
    "libultra/src/os/probetlb.s": ((0x8009af70,), (0x8009abc0,)),
    "libultra/src/os/setcompare.s": ((0x8009cd80,), (0x8009c9d0,)),
    "libultra/src/os/setfpccsr.s": ((0x8009b1d0,), (0x8009ae20,)),
    "libultra/src/os/setintmask.s": ((0x80099110, 0, 0x800afce0), (0x80098d60, 0, 0x800af910)),
    "libultra/src/os/setsr.s": ((0x8009b1b0,), (0x8009ae00,)),
    "libultra/src/os/unmaptlball.s": ((0x8009b280,), (0x8009aed0,)),
    "libultra/src/os/writebackdcache.s": ((0x800982c0,), (0x80097f10,)),
    "libultra/src/os/writebackdcacheall.s": ((0x80098c80,), (0x800988d0,)),
    "src/hasm/conv_mult_matrix.s": ((0x80075080,), (0x80074d50,)),
    "src/hasm/entrypoint.s": ((0x80000400, 0, 0, 0x800f8f30), (0x80000400, 0, 0, 0x800f93e0)),
    "src/hasm/lights2.s": ((0x80022a20,), (0x80022a40,)),
    "src/hasm/math_matrix.s": ((0x80049f10,), (0x80049c00,)),
    "src/hasm/ido/gen_anim_data.s": ((0x800740b0, 0x800a7240), (0x80073d80, 0x800a6ed0)),
    "src/hasm/ido/inflate.s": ((0x80072e40, 0, 0x800af140), (0x80072b70, 0, 0x800aed60)),
    "src/hasm/ido/refractOutputAssembler.s": ((0x80075e70, 0, 0, 0x800fd280), (0x80075b40, 0, 0, 0x800fd730)),
    "src/hasm/ido/math_interrupts.s": ((0x80048c50, 0x800a3650), (0x80048930, 0x800a32e0)),
    "src/hasm/ido/math_core.s": ((0x80048d50,), (0x80048a30,)),
    "src/hasm/ido/math_vectors.s": ((0x80049800, 0, 0x800ac930), (0x800494f0, 0, 0x800ac530)),
    "src/hasm/ido/math_angles.s": ((0x80049d80,), (0x80049a70,)),
    "src/hasm/ido/shadow_bounds.s": ((0x800208d0,), (0x800208f0,)),
    "src/hasm/ido/trackasm.s": ((0x8001ce50,), (0x8001ce70,)),
    "src/hasm/ido/trapDanglingJump.s": ((0x800546c0,), (0x800543f0,)),
}

MATH = {"asm_math_interrupts", "asm_math_core", "asm_math_vectors", "asm_math_angles"}
ENTRY = "asm_entrypoint"
GNU_AS = {ENTRY, "asm_conv_mult_matrix", "asm_math_matrix", "asm_lights2"}
SOURCES = {"asm_" + Path(path).stem: path for path in INPUTS}
LIBC_ALIASES = {
    "asm_bzero": {"bzero", "blkclr"},
    "asm_bcmp": {"bcmp"},
    "asm_bcopy": {"bcopy"},
}


def check_libc_aliases(unit, symbols):
    """The SDK exports each weak public name at the underscored routine's entry."""
    for name in LIBC_ALIASES.get(unit, ()):
        require(symbols.get(name) == ("STB_WEAK", ".text", 0) and
                symbols.get("_" + name) == ("STB_GLOBAL", ".text", 0),
                f"Unverified SDK entry alias {name}")


def placements(region):
    index = {"pal": 0, "jpn": 1}[region]
    result = {}
    for unit, path in SOURCES.items():
        values = INPUTS[path][index]
        if values is not None:
            result[unit] = values + (0,) * (4 - len(values))
    return result


def source_hashes(region):
    """The resident plan binds each assembly path, hash and placement."""
    return {unit: {"source": SOURCES[unit], "sha256": digest((ROOT / SOURCES[unit]).read_bytes())}
            for unit in placements(region)}


def assemble(folder, region, unit, *, tree, run, flags, defines, includes):
    path = SOURCES[unit]
    obj = folder / f"{unit}.o"
    inc = ["-I" + name for name in includes]
    if unit in GNU_AS:
        run(folder, "mips-linux-gnu-as", "-march=vr4300", "-32", "-G0",
            "--defsym", "ANTI_TAMPER=1", "--defsym", "_MIPS_SIM=1", "--defsym", "mips=1",
            "--defsym", f"VERSION_{region}=1", *inc, "-o", obj, path, cwd=tree)
        return
    # Retail Makefile overrides for SDK assembly and the RunLink dispatcher.
    options = ["-O1", "-mips1"]
    if unit in MATH or unit in ("asm_exceptasm", "asm_trapDanglingJump", "asm_shadow_bounds", "asm_trackasm", "asm_inflate",
                "asm_gen_anim_data", "asm_refractOutputAssembler"):
        options = ["-O2", "-mips3", "-32"]
    elif unit in LIBC_ALIASES:
        options = ["-O2", "-mips2"]
    elif unit in ("asm_writebackdcache", "asm_invaldcache", "asm_invalicache", "asm_unmaptlball"):
        options = ["-O1", "-mips2"]
    run(folder, "tools/ido-recomp/linux/cc", "-c", *flags, *defines, f"-DVERSION_{region}",
        '-DBUILD_VERSION_STRING="2.0I"', *inc, *options, "-w", "-o", obj, path, cwd=tree)
    run(folder, "mips-linux-gnu-strip", "--strip-unneeded", obj)
    if "-mips3" in options:
        # Same ELF header compatibility adjustment as the US assembly recipe.
        patchmips3.patch(obj)
