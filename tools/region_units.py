#!/usr/bin/env python3
"""Compile and link a PAL or Japanese cartridge from resident and overlay sources."""
import argparse
from collections import Counter
import json
import os
import re
import struct
import shutil
import subprocess
import tempfile
from concurrent.futures import ThreadPoolExecutor
from contextlib import contextmanager
from io import BytesIO
from pathlib import Path

from elftools.elf.elffile import ELFFile

import patch_symbols
import patchmips3
import region_calls
import regional
import region_asm as assembly
import region_fill
import retail_pixels
from regional import ROOT, REGIONS, digest, require
from runlink import USReference

FLAGS = "-G 0 -non_shared -Xcpluscomm -nostdinc -Wab,-r4300_mul".split()
DEFINES = ("-D_FINALROM -DNDEBUG -DTARGET_N64 -DF3DDKR_GBI -DN_MICRO -DANTI_TAMPER=1 "
           "-D_MIPS_SZLONG=32 -DRAREDIFFS -DJFGDIFFS -DBUILD_VERSION=6").split()
INCLUDES = (". include include/libc include/PR include/sys src libultra libultra/src/gu "
            "libultra/src/libc libultra/src/io libultra/src/sc libultra/src/os "
            "src/hasm/ido libultra/src/naudio").split()


def check_c(text, path):
    forbidden = r"\b(?:GLOBAL_ASM|INCLUDE_ASM|asm|__asm(?:__)?|incbin)\b"
    require(not re.search(forbidden, text, re.M | re.I), f"Assembly in active source {path}")
    require(text.startswith(f'# 1 "{path}"\n'), f"Missing or misattributed IDO expansion for {path}")
    for name in re.findall(r'^#\s*\d+\s+"([^"]+)"', text, re.M):
        if name.startswith("<"):
            continue
        item = Path(name)
        require(item.parts and item.parts[0] in ("src", "include", "libultra") and
                ".." not in item.parts and item.suffix in (".h", ".c"),
                f"Unexpected input {name} in {path}")


DELTA = 0x80000400 - 0x1000
KINDS = (".text", ".data", ".rodata", ".bss")
# Each row gives .text, .data, .rodata and .bss VMAs in this order.
# Zero means no input section. Determined from unique instruction runs,
# repeated address references and constant matches in each retail image.
PLACEMENTS = {
    "pal": {
        "audio_manager_1050": (0x80000450, 0, 0x800aa230, 0),
        "audiomgr": (0x80001a10, 0x800a0930, 0x800aa380, 0),
        "audio_manager_36D0": (0x80002810, 0x800a0a70, 0x800aa3e0, 0x800f2450),
        "audio_manager_4C50": (0x80003d90, 0, 0x800aa400, 0),
        "objects": (0x800047a0, 0, 0x800aa450, 0x800f26c0),
        "shadows": (0x8001d840, 0, 0x800abd10, 0),
        "track": (0x80012170, 0x800a0f40, 0x800ab7b0, 0x800f29d0),
        "charControl": (0x8002aee0, 0x800a3020, 0x800abfa0, 0x800f6800),
        "hit": (0x80079e00, 0, 0x800af500, 0),
        "saves": (0x8004b1c0, 0, 0x800acae0, 0),
        "fx": (0x80068660, 0x800a6a00, 0x800aef90, 0),
        "lights": (0x80020c00, 0, 0x800abd20, 0),
        "camlight": (0x80023a10, 0x800a1290, 0x800abd40, 0x800f55b0),
        "spranim": (0x80024eb0, 0, 0x800abd60, 0),
        "explosion": (0x800285f0, 0, 0x800abdb0, 0),
        "models": (0x8003b970, 0, 0x800ac320, 0),
        "boot": (0x8003f600, 0, 0x800ac650, 0x800f6ac0),
        "camera": (0x8003f740, 0x800a3140, 0x800ac680, 0x800f9f30),
        "staticcamera": (0x800427d0, 0, 0x800ac730, 0x800faae0),
        "joy": (0x800430e0, 0x800a3400, 0, 0x800faaf0),
        "level": (0x80043850, 0x800a3410, 0x800ac740, 0x800fab70),
        "main": (0x80044c50, 0, 0x800ac7d0, 0),
        "memory": (0x8004a520, 0x800a3660, 0x800ac960, 0x800fd2a0),
        "pi": (0x8004d4f0, 0x800a37b0, 0, 0x800fda40),
        "prnBorder": (0x8004d960, 0x800a37c0, 0, 0),
        "rcpFast3d": (0x8004dc30, 0, 0, 0),
        "sched": (0x8004f920, 0x800a3b30, 0x800acc50, 0x800fe3b0),
        "segSetBase": (0x800510b0, 0, 0, 0),
        "squads": (0x800510f0, 0x800a3b60, 0x800acfd0, 0x800fe400),
        "runLink": (0x80052a10, 0x800a3b70, 0x800ad3d0, 0x800fe500),
        "gameVi": (0x800548a0, 0x800a3b80, 0x800ad450, 0x800fe5c0),
        "textures": (0x800556c0, 0, 0x800ad490, 0),
        "screen": (0x800582d0, 0x800a51a0, 0x800ad650, 0),
        "menu": (0x80058670, 0, 0x800ad670, 0x800fe7b0),
        "weather": (0x8005ad10, 0x800a5bc0, 0x800ad8d0, 0x801002a0),
        "particles": (0x8005d070, 0, 0x800ad8e0, 0),
        "diprint": (0x80063af0, 0x800a6600, 0x800adb50, 0x801003c0),
        "diRcpTrace": (0x80065ef0, 0x800a6730, 0x800addc0, 0x80100d00),
        "diRcp": (0x80066190, 0, 0x800ade10, 0),
        "diCpu": (0x80066d90, 0, 0x800aea50, 0),
        "diCpuTraceCurrentStack": (0x80068650, 0, 0, 0),
        "font": (0x8006fe40, 0, 0x800af120, 0),
        "rzip": (0x800726f0, 0x800a7220, 0, 0x80103fa0),
        "subtitles": (0x800738c0, 0x800a7230, 0, 0x80103fb0),
        "anim": (0x80076250, 0, 0x800af290, 0),
        "fmvInit": (0x80083d00, 0, 0, 0x801048a0),
        "osBootRamTest": (0x80084410, 0, 0, 0),
        "gsSnd": (0x80084470, 0, 0x800af700, 0),
        "math_transform": (0x80048cb0, 0, 0, 0),
        "matrix_identity": (0x80049CF0, 0, 0, 0),
        "math_atan": (0x800914f0, 0, 0x800afc20, 0),
        "math_acosf": (0x80092ec0, 0, 0x800afc60, 0),
        "math_arc": (0x80093240, 0x800a9ba0, 0, 0),
    },
    "jpn": {
        "audio_manager_1050": (0x80000450, 0, 0x800a9ec0, 0),
        "audiomgr": (0x80001a10, 0x800a0580, 0x800aa010, 0),
        "audio_manager_36D0": (0x80002830, 0x800a06c0, 0x800aa070, 0x800f2900),
        "audio_manager_4C50": (0x80003db0, 0, 0x800aa090, 0),
        "objects": (0x800047c0, 0, 0x800aa0e0, 0x800f2b70),
        "shadows": (0x8001d860, 0, 0x800ab990, 0),
        "track": (0x800121b0, 0x800a0b90, 0x800ab430, 0x800f2e80),
        "charControl": (0x8002ae00, 0x800a2c70, 0x800abc20, 0x800f6cb0),
        "hit": (0x80079a50, 0, 0x800af130, 0),
        "saves": (0x8004aeb0, 0, 0x800ac6e0, 0),
        "fx": (0x80068490, 0x800a6690, 0x800aebb0, 0),
        "lights": (0x80020c20, 0, 0x800ab9a0, 0),
        "camlight": (0x80023a30, 0x800a0ee0, 0x800ab9c0, 0x800f5a60),
        "spranim": (0x80024ed0, 0, 0x800ab9e0, 0),
        "explosion": (0x80028510, 0, 0x800aba30, 0),
        "models": (0x8003b7e0, 0, 0x800abf30, 0),
        "boot": (0x8003f470, 0, 0x800ac260, 0x800f6f70),
        "camera": (0x8003f5b0, 0x800a2d90, 0x800ac290, 0x800fa3e0),
        "staticcamera": (0x800425d0, 0, 0x800ac340, 0x800faf90),
        "joy": (0x80042ee0, 0x800a3050, 0, 0x800fafa0),
        "level": (0x80043650, 0x800a3060, 0x800ac350, 0x800fb020),
        "main": (0x80044a50, 0, 0x800ac3e0, 0),
        "memory": (0x8004a210, 0x800a32f0, 0x800ac560, 0x800fd750),
        "pi": (0x8004d1e0, 0x800a3440, 0, 0x800fdf00),
        "prnBorder": (0x8004d650, 0x800a3450, 0, 0),
        "rcpFast3d": (0x8004d920, 0, 0, 0),
        "sched": (0x8004f610, 0x800a37c0, 0x800ac850, 0x800fe870),
        "segSetBase": (0x80050de0, 0, 0, 0),
        "squads": (0x80050e20, 0x800a37f0, 0x800acbe0, 0x800fe8c0),
        "runLink": (0x80052740, 0x800a3800, 0x800acfe0, 0x800fe9c0),
        "gameVi": (0x800545d0, 0x800a3810, 0x800ad060, 0x800fea80),
        "textures": (0x80055360, 0, 0x800ad0a0, 0),
        "screen": (0x80057f70, 0x800a4e30, 0x800ad260, 0),
        "menu": (0x80058310, 0, 0x800ad280, 0x800fec70),
        "weather": (0x8005ab40, 0x800a5850, 0x800ad4f0, 0x80100760),
        "particles": (0x8005cea0, 0, 0x800ad500, 0),
        "diprint": (0x80063920, 0x800a6290, 0x800ad770, 0x80100880),
        "diRcpTrace": (0x80065d20, 0x800a63c0, 0x800ad9e0, 0x801011c0),
        "diRcp": (0x80065fc0, 0, 0x800ada30, 0),
        "diCpu": (0x80066bc0, 0, 0x800ae670, 0),
        "diCpuTraceCurrentStack": (0x80068480, 0, 0, 0),
        "font": (0x8006fc70, 0, 0x800aed40, 0),
        "rzip": (0x80072420, 0x800a6eb0, 0, 0x80104460),
        "subtitles": (0x800735f0, 0x800a6ec0, 0, 0x80104470),
        "anim": (0x80075f20, 0, 0x800aeeb0, 0),
        "fmvInit": (0x80083950, 0, 0, 0x80104d60),
        "osBootRamTest": (0x80084060, 0, 0, 0),
        "gsSnd": (0x800840c0, 0, 0x800af330, 0),
        "math_transform": (0x80048990, 0, 0, 0),
        "matrix_identity": (0x800499E0, 0, 0, 0),
        "math_atan": (0x80091140, 0, 0x800af850, 0),
        "math_acosf": (0x80092b10, 0, 0x800af890, 0),
        "math_arc": (0x80092e90, 0x800a9830, 0, 0),
    },
}

# SDK input addresses use the same order as PLACEMENTS, trailing zeroes
# omitted. Each pair is (PAL, Japan).
SDK = {
    "flash/flashallerase": ((0x80084050,), (0x80083ca0,)),
    "flash/flashinit": ((0x80083db0, 0, 0, 0x801048f0), (0x80083a00, 0, 0, 0x80104db0)),
    "flash/flashreadarray": ((0x80084350,), (0x80083fa0,)),
    "flash/flashreadid": ((0x80083f30,), (0x80083b80,)),
    "flash/flashreadstatus": ((0x80083ea0,), (0x80083af0,)),
    "flash/flashreinit": ((0x80083d60,), (0x800839b0,)),
    "flash/flashsectorerase": ((0x80084120,), (0x80083d70,)),
    "gu/perspective": ((0x80075cf0, 0, 0x800af280), (0x800759c0, 0, 0x800aeea0)),
    "gu/sqrtf": ((0x800973b0,), (0x80097000,)),
    "gu/sinf": ((0x800973c0, 0, 0x800afc80), (0x80097010, 0, 0x800af8b0)),
    "io/ai": ((0x8009af40,), (0x8009ab90,)),
    "io/aigetlen": ((0x800972e0,), (0x80096f30,)),
    "io/aisetfreq": ((0x80096cc0,), (0x80096910,)),
    "io/aisetnextbuf": ((0x80097060, 0x800a9cd0), (0x80096cb0, 0x800a9960)),
    "io/cartrominit": ((0x800983c0, 0x800a9d00, 0, 0x80104de0), (0x80098010, 0x800a9990, 0, 0x801052a0)),
    "io/contpfs": ((0x80095b00, 0x800a9cc0, 0, 0x80104bc0), (0x80095750, 0x800a9950, 0, 0x80105080)),
    "io/contramread": ((0x800958d0, 0x800a9cb0), (0x80095520, 0x800a9940)),
    "io/contramwrite": ((0x800968e0,), (0x80096530,)),
    "io/contreaddata": ((0x80097f80,), (0x80097bd0,)),
    "io/controller": ((0x80097bc0, 0x800a9cf0, 0, 0x80104d50), (0x80097810, 0x800a9980, 0, 0x80105210)),
    "io/crc": ((0x8009ab50,), (0x8009a7a0,)),
    "io/devmgr": ((0x8009a2a0, 0, 0x800afd60), (0x80099ef0, 0, 0x800af990)),
    "io/dp": ((0x8009bca0,), (0x8009b8f0,)),
    "io/dpsetnextbuf": ((0x80099570,), (0x80099210,)),
    "io/dpsetstat": ((0x800982b0,), (0x80097f00,)),
    "io/epidma": ((0x8009a8e0,), (0x8009a530,)),
    "io/epilinkhandle": ((0x8009a7f0,), (0x8009a440,)),
    "io/epirawdma": ((0x8009a0c0,), (0x80099d10,)),
    "io/epirawread": ((0x8009be90,), (0x8009bae0,)),
    "io/epirawwrite": ((0x8009bd30,), (0x8009b980,)),
    "io/epiread": ((0x8009a890,), (0x8009a4e0,)),
    "io/epiwrite": ((0x8009a840,), (0x8009a490,)),
    "io/leointerrupt": ((0x800740a0, 0, 0, 0x80103ff0), (0x80073d70, 0, 0, 0x801044b0)),
    "io/motor": ((0x80093450, 0, 0, 0x80104a80), (0x800930a0, 0, 0, 0x80104f40)),
    "io/pfsallocatefile": ((0x800953d0,), (0x80095020,)),
    "io/pfschecker": ((0x80093da0,), (0x800939f0,)),
    "io/pfsdeletefile": ((0x80098670,), (0x800982c0,)),
    "io/pfsfilestate": ((0x80094bc0,), (0x80094810,)),
    "io/pfsfreeblocks": ((0x80093b60,), (0x800937b0,)),
    "io/pfsgetstatus": ((0x800966a0,), (0x800962f0,)),
    "io/pfsinit": ((0x80093d00,), (0x80093950,)),
    "io/pfsisplug": ((0x80093860, 0, 0, 0x80104b80), (0x800934b0, 0, 0, 0x80105040)),
    "io/pfsnumfiles": ((0x80094a90,), (0x800946e0,)),
    "io/pfsreadwritefile": ((0x80094f70,), (0x80094bc0,)),
    "io/pfsreformat": ((0x80094750,), (0x800943a0,)),
    "io/pfssearchfile": ((0x80094da0,), (0x800949f0,)),
    "io/pfsselectbank": ((0x80095850,), (0x800954a0,)),
    "io/piacs": ((0x80099ed0, 0x800aa0f0, 0, 0x801051c0), (0x80099b20, 0x800a9d80, 0, 0x80105680)),
    "io/pidma": ((0x800972f0,), (0x80096f40,)),
    "io/pigetcmdq": ((0x8009b180,), (0x8009add0,)),
    "io/pimgr": ((0x80072580, 0x800a71f0, 0, 0x80103b60), (0x800722b0, 0x800a6e80, 0, 0x80104020)),
    "io/pirawdma": ((0x80099ff0,), (0x80099c40,)),
    "io/si": ((0x8009cd50,), (0x8009c9a0,)),
    "io/siacs": ((0x8009a9e0, 0x800aa120, 0, 0x80105390), (0x8009a630, 0x800a9db0, 0, 0x80105850)),
    "io/sirawdma": ((0x8009aaa0,), (0x8009a6f0,)),
    "io/sirawread": ((0x8009b1e0,), (0x8009ae30,)),
    "io/sirawwrite": ((0x8009b230,), (0x8009ae80,)),
    "io/sp": ((0x8009bc60,), (0x8009b8b0,)),
    "io/spgetstat": ((0x8009bc90,), (0x8009b8e0,)),
    "io/sprawdma": ((0x8009bbd0,), (0x8009b820,)),
    "io/spsetpc": ((0x8009bb90,), (0x8009b7e0,)),
    "io/spsetstat": ((0x800982a0,), (0x80097ef0,)),
    "io/sptask": ((0x800991b0, 0, 0, 0x80105180), (0x80098e00, 0, 0, 0x80105640)),
    "io/sptaskyield": ((0x80099620,), (0x800992c0,)),
    "io/sptaskyielded": ((0x80099470,), (0x80099110,)),
    "io/vi": ((0x8009adf0, 0x800aa130), (0x8009aa40, 0x800a9dc0)),
    "io/viblack": ((0x80099030,), (0x80098c80,)),
    "io/vigetcurrcontext": ((0x8009b820,), (0x8009b470,)),
    "io/vigetcurrframebuf": ((0x800994f0,), (0x80099190,)),
    "io/vigetnextframebuf": ((0x80099530,), (0x800991d0,)),
    "io/vimgr": ((0x80098cb0, 0x800a9d10, 0, 0x80104e60), (0x80098900, 0x800a99a0, 0, 0x80105320)),
    "io/visetevent": ((0x800990a0,), (0x80098cf0,)),
    "io/visetmode": ((0x80098fc0,), (0x80098c10,)),
    "io/visetspecial": ((0x80099640,), (0x800992e0,)),
    "io/viswapbuf": ((0x80099800,), (0x800990c0,)),
    "io/viswapcontext": ((0x8009b830,), (0x8009b480,)),
    "libc/ldiv": ((0x8009daf0,), (0x8009d740,)),
    "libc/ll": ((0x80099850,), (0x800994a0,)),
    "libc/llcvt": ((0x80097580, 0, 0x800afcd0), (0x800971d0, 0, 0x800af900)),
    "libc/string": ((0x80099b10,), (0x80099760,)),
    "libc/syncprintf": ((0x8009a980,), (0x8009a5d0,)),
    "libc/xldtob": ((0x8009d030, 0, 0x800afe90), (0x8009cc80, 0, 0x800afac0)),
    "libc/xlitob": ((0x8009cd90, 0x800aa200), (0x8009c9e0, 0x800a9e90)),
    "libc/xprintf": ((0x8009c090, 0x800aa1b0, 0x800afd90), (0x8009bce0, 0x800a9e40, 0x800af9c0)),
    "naudio/alsurround": ((0x8008b510, 0, 0, 0x80104a60), (0x8008b160, 0, 0, 0x80104f20)),
    "naudio/cents2ratio": ((0x8008b470, 0, 0x800afb60), (0x8008b0c0, 0, 0x800af790)),
    "naudio/n_alcspchan": ((0x8008c770,), (0x8008c3c0,)),
    "naudio/n_alsynsetdistort": ((0x8008eb70,), (0x8008e7c0,)),
    "naudio/n_alsynsetlpffreq": ((0x8008db10,), (0x8008d760,)),
    "naudio/n_alsynsetlpfgain": ((0x8008dbc0,), (0x8008d810,)),
    "naudio/n_auxbus": ((0x800916f0, 0, 0x800afc40), (0x80091340, 0, 0x800af870)),
    "naudio/n_cseq": ((0x8008ec20,), (0x8008e870,)),
    "naudio/n_cspgetstate": ((0x80089c40,), (0x80089890,)),
    "naudio/n_cspgettempo": ((0x80086860,), (0x800864b0,)),
    "naudio/n_csplayer": ((0x800868b0, 0x800a9840, 0x800af850, 0x80104a20), (0x80086500, 0x800a94d0, 0x800af480, 0x80104ee0)),
    "naudio/n_cspmessage": ((0x8008a700,), (0x8008a350,)),
    "naudio/n_cspplay": ((0x8008a680,), (0x8008a2d0,)),
    "naudio/n_cspsendmidi": ((0x80091450,), (0x800910a0,)),
    "naudio/n_cspsetchlvol": ((0x80089ad0,), (0x80089720,)),
    "naudio/n_cspsetpan": ((0x80089bd0,), (0x80089820,)),
    "naudio/n_cspsetseq": ((0x8008a630,), (0x8008a280,)),
    "naudio/n_cspsettempo": ((0x80089b40,), (0x80089790,)),
    "naudio/n_cspsetvol": ((0x80086810,), (0x80086460,)),
    "naudio/n_cspstop": ((0x8008a6c0,), (0x8008a310,)),
    "naudio/n_csq": ((0x80089c60,), (0x800898b0,)),
    "naudio/n_drvrNew": ((0x8008dc70, 0x800a9a60, 0x800afb70), (0x8008d8c0, 0x800a96f0, 0x800af7a0)),
    "naudio/n_env": ((0x80090460, 0x800a9aa0, 0x800afbd0), (0x800900b0, 0x800a9730, 0x800af800)),
    "naudio/n_event": ((0x8008b720, 0, 0, 0x80104a70), (0x8008b370, 0, 0, 0x80104f30)),
    "naudio/n_load": ((0x80091f50,), (0x80091ba0,)),
    "naudio/n_mainbus": ((0x80091be0,), (0x80091830,)),
    "naudio/n_resample": ((0x80092fa0, 0, 0x800afc70), (0x80092bf0, 0, 0x800af8a0)),
    "naudio/n_resample2": ((0x80092aa0, 0, 0x800afc50), (0x800926f0, 0, 0x800af880)),
    "naudio/n_reverb": ((0x8008edb0, 0, 0x800afba0), (0x8008ea00, 0, 0x800af7d0)),
    "naudio/n_save": ((0x800903c0,), (0x80090010,)),
    "naudio/n_seqplayer": ((0x8008c9b0,), (0x8008c600,)),
    "naudio/n_sl": ((0x8008a7b0, 0x800a9a40), (0x8008a400, 0x800a96d0)),
    "naudio/n_synaddplayer": ((0x8008bd80,), (0x8008b9d0,)),
    "naudio/n_synallocfx": ((0x8008ed20,), (0x8008e970,)),
    "naudio/n_synallocvoice": ((0x8008bed0,), (0x8008bb20,)),
    "naudio/n_syndelete": ((0x8008ed00,), (0x8008e950,)),
    "naudio/n_synfreevoice": ((0x8008c690,), (0x8008c2e0,)),
    "naudio/n_syngetfxref": ((0x8008e980,), (0x8008e5d0,)),
    "naudio/n_synsetfxmix": ((0x8008c540,), (0x8008c190,)),
    "naudio/n_synsetfxparam": ((0x8008ea70, 0, 0x800afb90), (0x8008e6c0, 0, 0x800af7c0)),
    "naudio/n_synsetpan": ((0x8008c3e0,), (0x8008c030,)),
    "naudio/n_synsetpitch": ((0x8008c490,), (0x8008c0e0,)),
    "naudio/n_synsetpriority": ((0x800914d0,), (0x80091120,)),
    "naudio/n_synsetvol": ((0x8008c1e0,), (0x8008be30,)),
    "naudio/n_synstartvoiceparam": ((0x8008c2b0,), (0x8008bf00,)),
    "naudio/n_synstopvoice": ((0x8008c5f0,), (0x8008c240,)),
    "naudio/n_synthesizer": ((0x8008a9a0, 0x800a9a50, 0x800afb50), (0x8008a5f0, 0x800a96e0, 0x800af780)),
    "naudio/sl": ((0x8008a920,), (0x8008a570,)),
    "naudio/slHeap": ((0x8008a870,), (0x8008a4c0,)),
    "os/createmesgqueue": ((0x80096e20,), (0x80096a70,)),
    "os/createthread": ((0x80075c00,), (0x800758d0,)),
    "os/destroythread": ((0x8009a6f0,), (0x8009a340,)),
    "os/getactivequeue": ((0x80099bb0,), (0x80099800,)),
    "os/getthreadpri": ((0x80099f90,), (0x80099be0,)),
    "os/gettime": ((0x80098210,), (0x80097e60,)),
    "os/initialize": ((0x80097790, 0x800a9ce0, 0, 0x80104cc0), (0x800973e0, 0x800a9970, 0, 0x80105180)),
    "os/jammesg": ((0x8009b030,), (0x8009ac80,)),
    "os/recvmesg": ((0x80096b80,), (0x800967d0,)),
    "os/resetglobalintmask": ((0x8009bcd0,), (0x8009b920,)),
    "os/sendmesg": ((0x80097190,), (0x80096de0,)),
    "os/seteventmesg": ((0x80097b50, 0, 0, 0x80104cd0), (0x800977a0, 0, 0, 0x80105190)),
    "os/setglobalintmask": ((0x8009bff0,), (0x8009bc40,)),
    "os/setthreadpri": ((0x80097a70,), (0x800976c0,)),
    "os/settime": ((0x800981e0,), (0x80097e30,)),
    "os/settimer": ((0x8009b340,), (0x8009af90,)),
    "os/startthread": ((0x80096e50,), (0x80096aa0,)),
    "os/stopthread": ((0x80096fa0,), (0x80096bf0,)),
    "os/thread": ((0x8009a6b0, 0x800aa100), (0x8009a300, 0x800a9d90)),
    "os/timerintr": ((0x8009b420, 0x800aa1a0, 0, 0x801053b0), (0x8009b070, 0x800a9e30, 0, 0x80105870)),
    "os/virtualtophysical": ((0x80097110,), (0x80096d60,)),
    "os/yieldthread": ((0x8009c040,), (0x8009bc90,)),
}

SDK_PATHS = {"sdk_" + Path(path).name: f"libultra/src/{path}.c" for path in SDK}
for path, placements in SDK.items():
    for region, positions in zip(("pal", "jpn"), placements, strict=True):
        if positions:
            PLACEMENTS[region]["sdk_" + Path(path).name] = positions + (0,) * (4 - len(positions))

for region in PLACEMENTS:
    PLACEMENTS[region].update(assembly.placements(region))

PINS = {
    "pal": "4ab2af56af6e019d582cb61923643aae08e649ba463b44d533434403ee0579f5",
    "jpn": "eb82b21d70d9c921b407c5aa721fbb6014da9fb29959daaba2dd7208bd075e8a",
}


def source(unit):
    if unit in assembly.SOURCES:
        return assembly.SOURCES[unit]
    if unit in SDK_PATHS:
        return SDK_PATHS[unit]
    if unit == "matrix_identity":
        return "src/math/matrix_identity.c"
    directory = "src/math" if unit.startswith("math_") else "src"
    return f"{directory}/{unit}.c"


def run(folder, *args, cwd=ROOT):
    env = dict(os.environ, TMPDIR=str(folder), PYTHONDONTWRITEBYTECODE="1")
    result = subprocess.run(args, cwd=cwd, env=env, capture_output=True)
    if result.returncode:
        source_path = next((str(arg) for arg in reversed(args) if str(arg).endswith((".c", ".s"))), "")
        lines = (result.stderr or result.stdout).decode(errors="replace").splitlines()
        # IDO may emit many header warnings before reporting the first error.
        first = next((i for i, line in enumerate(lines)
                      if re.search(r"\b(?:error|fatal|undefined reference)\b", line, re.I)), None)
        detail = "\n".join(lines[first:] if first is not None else lines[-8:])
        tool = f"{args[0]} {source_path}".strip()
        raise ValueError(f"{tool} failed in {folder}: {detail[:2000]}")
    return result.stdout


def sdk_options(folder):
    """Query inherited retail SDK target variables without any build recipes.

    The Makefile specifies the retail libultra IO profiles. Regional
    VERSION_* macros are passed separately to the actual compilers.
    """
    makefile = (ROOT / "Makefile").read_text()
    start = makefile.index("$(BUILD_DIR)/$(LIBULTRA_DIR)/src/flash/%.c.o: MIPSISET")
    end = makefile.index("$(BUILD_DIR)/$(SRC_DIR)/gsSnd.c.o: OPT_FLAGS", start)
    rules = r'''VERSION := us
BUILD_DIR := build
LIBULTRA_DIR := libultra
OPT_FLAGS := -O2
MIPSISET := -mips1
LIBULTRA_VERSION_DEFINE := -DBUILD_VERSION=6 -DBUILD_VERSION_STRING=\"2.0I\"
'''
    query = folder / "sdk.mk"
    query.write_text(rules + makefile[start:end] + """
build/%.c.o:
\t@echo SDK_FLAGS $*.c $(LIBULTRA_VERSION_DEFINE) $(OPT_FLAGS) $(MIPSISET)
""")
    targets = [f"build/{path}.o" for path in SDK_PATHS.values()]
    # Recursive make mixes directory messages into stdout. Parse only tagged rows.
    output = run(folder, "make", "-srRf", query, *targets, cwd=folder)
    rows = (line.split() for line in output.decode().splitlines() if line.startswith("SDK_FLAGS "))
    options = {path: flags for _, path, *flags in rows}
    require(set(options) == set(SDK_PATHS.values()), "Incomplete SDK flag table")
    require(fingerprint(options) == "dd96455f6de78a32c81adf01e72558fe58b03fef5c22dcbdce30b5c4085ec227",
            "Review changed SDK build flags before accepting the new profile")
    return options


@contextmanager
def source_tree(sources, *, region, rom):
    """Stage selected C, pinned assembly and headers. Generate pixels for this cartridge."""
    with tempfile.TemporaryDirectory(prefix="jfg-source-") as tmp:
        tree = Path(tmp)
        inputs = {Path(name) for name in sources}
        allowed_asm = {Path(name) for name in assembly.SOURCES.values()}
        if any(Path(assembly.SOURCES[unit]) in inputs for unit in assembly.GNU_AS):
            allowed_asm.add(Path("include/macro.inc"))
            inputs.add(Path("include/macro.inc"))
        for directory in ("include", "libultra", "src"):
            inputs.update(p.relative_to(ROOT) for p in (ROOT / directory).rglob("*.h")
                          if "jfg_pixels" not in p.parts)
        for name in INCLUDES:
            (tree / name).mkdir(parents=True, exist_ok=True)
        for path in inputs:
            require(not path.is_absolute() and ".." not in path.parts and
                    path.parts[0] in ("include", "libultra", "src") and
                    (path.suffix in (".c", ".h") or path in allowed_asm), f"Invalid source path {path}")
            (tree / path).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(ROOT / path, tree / path)
        retail_pixels.write_headers(tree, region, rom)
        shutil.copytree(ROOT / "tools/ido-recomp/linux", tree / "tools/ido-recomp/linux")
        yield tree


def compile_file(tree, path, obj, flags, opt):
    """Check the active input, then compile it directly with the regional IDO options."""
    temp = obj.parent if tree == ROOT else tree
    options = [*FLAGS, *flags, *opt]
    compiler = "tools/ido-recomp/linux/cc"
    # IDO invokes the ucode linker with -E -O3. The same macros and ISA
    # expand at -O2. Keep the actual compiler options below unchanged.
    expand = ["-O2" if item == "-O3" else item for item in options]
    pp = run(temp, compiler, "-E", *expand, "-Wp,-Xcpluscomm", path, cwd=tree)
    check_c(pp.decode(errors="replace"), path)
    run(temp, compiler, "-c", *options, "-o", obj, path, cwd=tree)


def compile_unit(folder, region, unit, sdk, *, tree=ROOT, traps=None):
    path = source(unit)
    obj = folder / f"{unit}.o"
    if unit in assembly.SOURCES:
        assembly.assemble(folder, region, unit, tree=tree, run=run, flags=FLAGS, defines=DEFINES, includes=INCLUDES)
        if unit == "asm_refractOutputAssembler":
            if traps is None:
                traps = tuple(patch_symbols.read_symbol_names(ROOT / "ver/symbols/overlay_funcs_to_trap.txt"))
            patch_symbols.patch_symbols(obj, obj, traps, record=True, verbose=False)
        return unit, ELFFile(BytesIO(obj.read_bytes()))
    flags = [*DEFINES[:-1], f"-DVERSION_{region}"]
    options = sdk.get(path, [DEFINES[-1], '-DBUILD_VERSION_STRING="2.0I"', "-O2", "-mips1"])
    flags.extend(x for x in options if x.startswith("-D"))
    flags.extend("-I" + item for item in INCLUDES)
    opt = [x for x in options if not x.startswith("-D")]
    if unit == "math_transform":
        opt = ["-O3", "-mips2"]
    elif unit == "matrix_identity":
        opt = ["-O2", "-mips2"]
    elif unit.startswith("math_") or unit == "gsSnd":
        opt = ["-g", "-mips2"]
    elif unit == "diCpuTraceCurrentStack":
        opt = ["-dollar", "-mips1"]
    compile_file(tree, path, obj, flags, opt)
    if unit not in SDK_PATHS:
        if traps is None:
            traps = tuple(patch_symbols.read_symbol_names(ROOT / "ver/symbols/overlay_funcs_to_trap.txt"))
        patch_symbols.patch_symbols(obj, obj, traps, record=True, verbose=False)
    elif "-mips3" in opt:
        patchmips3.patch(obj)
    return unit, ELFFile(BytesIO(obj.read_bytes()))


def compile_all(folder, region, *, rom):
    sdk = sdk_options(folder)
    traps = tuple(patch_symbols.read_symbol_names(ROOT / "ver/symbols/overlay_funcs_to_trap.txt"))
    units = PLACEMENTS[region]
    sources = (source(unit) for unit in units)
    with source_tree(sources, region=region, rom=rom) as tree, ThreadPoolExecutor(8) as pool:
        return dict(pool.map(lambda name: compile_unit(folder, region, name, sdk, tree=tree, traps=traps),
                             units))


def nonoverlap(spans):
    previous = 0
    for start, stop, label in sorted(spans):
        require(previous <= start < stop, f"Overlapping or empty span at {start:#x}: {label}")
        previous = stop


def inspect(region, objects):
    sections, functions, defined = {}, {}, {}
    spans = []
    for unit, elf in objects.items():
        expected = dict(zip(KINDS, PLACEMENTS[region][unit], strict=True))
        ignored = {".options", ".reginfo"}
        if unit in assembly.GNU_AS:
            ignored.add(".MIPS.abiflags")  # GNU as ABI metadata
        actual = {s.name: s for s in elf.iter_sections() if s["sh_size"] and s["sh_flags"] & 2
                  and s.name not in ignored}
        require(set(actual) == {k for k, a in expected.items() if a}, f"Section inventory changed in {unit}")
        sections[unit] = {}
        for kind, sec in actual.items():
            start = expected[kind]
            size = sec["sh_size"]
            require(start % 16 == size % 16 == 0, f"Unexpected alignment in {unit} {kind}")
            end = regional.profile(region).cpu_end + DELTA
            if kind == ".text":
                if unit == assembly.ENTRY:
                    require((start, size) == (0x80000400, 0x50), "Unexpected entrypoint extent")
                else:
                    require(0x80000450 <= start and start + size <= end, f"Non-CPU text in {unit}")
            else:
                require(start >= end + regional.RSP_SIZE, f"Data in CPU or RSP interval in {unit}")
            sections[unit][kind] = [start, size]
            spans.append((start, start + size, unit + kind))
        functions[unit] = {}
        aliases = {}
        for sym in elf.get_section_by_name(".symtab").iter_symbols():
            idx = sym["st_shndx"]
            if not isinstance(idx, int) or not idx:
                continue
            kind = elf.get_section(idx).name
            if kind not in actual:
                continue
            addr = expected[kind] + sym["st_value"]
            if unit in assembly.LIBC_ALIASES and sym["st_info"]["type"] == "STT_FUNC":
                aliases[sym.name] = (sym["st_info"]["bind"], kind, sym["st_value"])
            if (sym["st_info"]["bind"] == "STB_GLOBAL"
                    or sym.name in assembly.LIBC_ALIASES.get(unit, ())):
                require(sym.name not in defined, f"Duplicate definition {sym.name}")
                defined[sym.name] = addr
            if sym["st_info"]["type"] == "STT_FUNC":
                functions[unit][sym.name] = [addr, sym["st_size"]]
        assembly.check_libc_aliases(unit, aliases)
        require(functions[unit], f"No functions in {unit}")
    nonoverlap(spans)
    return sections, functions, defined


def word(data, pos):
    return struct.unpack_from(">I", data, pos)[0]


def address(data, hi, lo):
    return (word(data, hi) << 16) + struct.unpack_from(">h", data, lo + 2)[0]


def dependencies(objects, sections, rom):
    """Recover only undefined addresses. ld resolves all compiled definitions."""
    values, sites = {}, {}
    for unit, elf in objects.items():
        symbols = elf.get_section_by_name(".symtab")
        sites[unit] = {}
        for kind, (addr, size) in sections[unit].items():
            rel = elf.get_section_by_name(".rel" + kind)
            if not rel:
                continue
            obj = elf.get_section_by_name(kind).data()
            target = rom[addr - DELTA:addr - DELTA + size]
            high = None
            for item in rel.iter_relocations():
                sym = symbols.get_symbol(item["r_info_sym"])
                if sym["st_shndx"] != "SHN_UNDEF":
                    continue
                i, t = item["r_offset"], item["r_info_type"]
                sites[unit].setdefault(sym.name, []).append(addr + i)
                if t == 5:
                    require(high is None, f"Unpaired HI16 in {unit}")
                    high = (sym.name, i)
                    continue
                if t == 6:
                    if high is None:  # additional LO16 using an earlier HI16
                        continue
                    require(high[0] == sym.name, f"Mismatched HI16/LO16 in {unit}")
                    value = address(target, high[1], i) - address(obj, high[1], i)
                    high = None
                elif t == 4:
                    value = 0x80000000 + 4 * ((word(target, i) & 0x3ffffff) - (word(obj, i) & 0x3ffffff))
                elif t == 2:
                    value = word(target, i) - word(obj, i)
                else:
                    raise ValueError(f"Unsupported MIPS relocation {t} in {unit}")
                value &= 0xffffffff
                require(values.setdefault(sym.name, value) == value, f"Inconsistent binding {sym.name}")
            require(high is None, f"Incomplete HI16 in {unit}")
    require(set(values) == {k for group in sites.values() for k in group}, "Unresolved relocation")
    return values, sites


def plan(region, objects, rom):
    sections, functions, defined = inspect(region, objects)
    values, sites = dependencies(objects, sections, rom)
    for name in values.keys() & defined.keys():
        require(values[name] == defined[name], f"Definition differs from references to {name}")
    hashes = {}
    for unit, parts in sections.items():
        hashes[unit] = {kind: digest(rom[a - DELTA:a - DELTA + n])
                        for kind, (a, n) in parts.items() if kind != ".bss"}
    checked = assembly.source_hashes(region)
    require(set(checked) == sections.keys() & assembly.SOURCES.keys(), "Missing assembly input")
    return dict(region=region, assembly=checked, sections=sections, functions=functions, hashes=hashes,
                dependencies=sites, external={k: v for k, v in values.items() if k not in defined})


def fingerprint(meta):
    return digest(json.dumps(meta, sort_keys=True, separators=(",", ":")).encode())


def check_plan(region, meta):
    require(meta.get("assembly") == assembly.source_hashes(region), "Changed regional assembly input")
    require(meta["region"] == region and fingerprint(meta) == PINS[region],
            f"{region} resident unit inventory, dependencies or layout changed")


def check_imports(objects, meta):
    """Recheck relocation names and sites even when aliases resolve equally."""
    for unit, elf in objects.items():
        sites = {}
        symbols = elf.get_section_by_name(".symtab")
        # dependencies() records sites in ELF section order. A JSON writer
        # can reorder the section keys without changing any of the bindings.
        parts = meta["sections"][unit]
        for section in elf.iter_sections():
            kind = section.name
            if kind not in parts:
                continue
            base, _ = parts[kind]
            rel = elf.get_section_by_name(".rel" + kind)
            if rel:
                for entry in rel.iter_relocations():
                    sym = symbols.get_symbol(entry["r_info_sym"])
                    if sym["st_shndx"] == "SHN_UNDEF":
                        sites.setdefault(sym.name, []).append(base + entry["r_offset"])
        require(sites == meta["dependencies"][unit], f"Changed import sites for {unit}")


def source_link(folder, meta):
    script = [f"{name} = {addr:#x};" for name, addr in meta["external"].items()]
    script.append("SECTIONS {")
    fill = region_fill.span(meta)
    script.append(f"  .count_fill {fill:#x} : {{ . += {region_fill.SIZE:#x}; }}")
    # Match the regional main linker SUBALIGN even when IDO requests 32 (vimgr/devmgr).
    for unit, parts in meta["sections"].items():
        for kind, (addr, _) in parts.items():
            script.append(f"  .{unit}{kind} {addr:#x} : SUBALIGN(16) {{ {unit}.o({kind}) }}")
    script.append("  /DISCARD/ : { *(*) }\n}")
    (folder / "resident.ld").write_text("\n".join(script) + "\n")
    run(folder, "mips-linux-gnu-ld", "-T", "resident.ld", "-Map", "resident.map",
        "-o", "resident.elf", cwd=folder)
    elf = ELFFile(BytesIO((folder / "resident.elf").read_bytes()))
    reserved = elf.get_section_by_name(".count_fill")
    require(reserved and reserved["sh_addr"] == fill and reserved["sh_size"] == region_fill.SIZE
            and not any(reserved.data()), "Bad source-only linker fill")
    for unit, parts in meta["sections"].items():
        for kind, (addr, size) in parts.items():
            sec = elf.get_section_by_name("." + unit + kind)
            require(sec and (sec["sh_addr"], sec["sh_size"]) == (addr, size),
                    f"Displaced {unit}{kind}")
            if kind != ".bss":
                expected = meta["hashes"][unit][kind]
                require(digest(sec.data()) == expected, f"Mismatch {unit}{kind}")


def attribute(rows, meta):
    """Keep function boundaries. Reconcile only the independently verified osGetCount fill."""
    result = [dict(row) for row in rows]
    require(all(r["state"] == "fallback" for r in rows), "Expected uncredited reference")
    if "region" in meta:
        region_fill.span(meta)
        result = region_fill.reconcile(meta["region"], result)
    for unit, parts in meta["sections"].items():
        start, size = parts[".text"]
        end = start + size
        cursor = start
        names = {a: name for name, (a, _) in meta["functions"][unit].items()}
        if unit in assembly.LIBC_ALIASES:
            names[start] = unit.removeprefix("asm_")
        for row in result:
            if row["module"] != ".main":
                continue
            addr = row["address"]
            stop = addr + row["size"]
            if addr < end and start < stop:
                require(addr == cursor and stop <= end and row["state"] == "fallback" and
                        row["rom"] == addr - DELTA, f"Partial or overlapping range in {unit}")
                state = "assembly" if unit in assembly.SOURCES else "C"
                row.update(state=state, source=source(unit), name=names.get(addr, row["name"]))
                cursor = stop
        require(cursor == end, f"Gap in {unit} coverage")
    return result


def gaps(lo, hi, inputs):
    """Partition [lo,hi) into input spans and uncovered gaps."""
    cursor = lo
    for start, end, item in sorted(inputs):
        require(cursor <= start < end <= hi, f"Overlapping or out-of-bounds {item}")
        if cursor < start:
            yield cursor, start, None
        yield start, end, item
        cursor = end
    if cursor < hi:
        yield cursor, hi, None


def data_gap(folder, rom, region, a, b):
    """Only non-executable, non-RSP data after the entire resident text."""
    data_end = {"pal": 0xB1A30, "jpn": 0xB1660}[region]
    require(regional.profile(region).cpu_end + regional.RSP_SIZE <= a - DELTA < b - DELTA <=
            data_end, f"Unsafe data gap {a:#x}..{b:#x}")
    item = folder / f"data-{a:x}.bin"
    item.write_bytes(rom[a - DELTA:b - DELTA])
    run(folder, "mips-linux-gnu-ld", "-r", "-b", "binary", "-o", item.with_suffix(".o"),
        item.name, cwd=folder)
    return f"{item.with_suffix('.o')}(.data);"


def combined_object(folder, unit):
    suffix = ".s.o" if unit in assembly.SOURCES else ".c.o"
    return folder / (unit + suffix)


def replacement_script(folder, ref, meta, rom):
    region = meta["region"]
    work = Path(ref["work"])
    script = (work / f"ver/jfg.{region}.ld").read_text()
    original = ELFFile(BytesIO(Path(ref["elf"]).read_bytes()))
    idx = {original.get_section_index(key) for key in (".main", ".main_bss")}
    syms = list(original.get_section_by_name(".symtab").iter_symbols())
    bounds = {s.name: s["st_value"] for s in syms if s.name.startswith("main_")}
    # A US address-derived C name may also label unrelated regional assembly.
    # Namespace symbols only, leaving all section contents and bindings intact.
    for unit in meta["sections"]:
        run(folder, "mips-linux-gnu-objcopy", "--prefix-symbols=resident_",
            folder / f"{unit}.o", combined_object(folder, unit))
    # Keep the stage's output section boundaries. PAL's single .data
    # container also holds the input .rodata constants.
    placed = set()
    # Startup code has its own output section. The thread stack belongs in
    # main BSS. Remove all staged entrypoint inputs, including empty sections.
    entry = assembly.ENTRY
    fallback = f"build_{region}/src_{region}/hasm/entrypoint.s.o"
    for kind in KINDS:
        old = f"{fallback}({kind});"
        require(script.count(old) == 1, f"Unexpected entry input {old}")
        new = f"{combined_object(folder, entry)}(.text);" if kind == ".text" else ""
        script = script.replace(old, new)
    placed.add((entry, ".text"))
    for kind in KINDS:
        label = "main_" + kind[1:].upper()
        lo, hi = bounds[label + "_START"], bounds[label + "_END"]
        selections = []
        if kind == ".text":
            start = region_fill.span(meta)
            require(not any(rom[start - DELTA:start - DELTA + region_fill.SIZE]), "Nonzero reference fill")
            selections.append((start, start + region_fill.SIZE, f". += {region_fill.SIZE:#x};"))
        for unit, parts in meta["sections"].items():
            for section, (addr, size) in parts.items():
                if lo <= addr < hi:
                    require(section == kind or (region == "pal" and kind == ".data" and section == ".rodata"),
                            f"Wrong output section for {unit}{section}")
                    selections.append((addr, addr + size, f"{combined_object(folder, unit)}({section});"))
                    placed.add((unit, section))
        lines = []
        for a, b, item in gaps(lo, hi, selections):
            if item:
                lines.append(item)
            elif kind == ".text":
                # The RSP microcode immediately follows main CPU text.
                rsp = DELTA + regional.profile(region).cpu_end
                require((a, b) == (rsp, rsp + regional.RSP_SIZE),
                        f"Uncovered CPU text at {a:#x}..{b:#x}")
                lines.append(f"build_{region}/asm_{region}/data/rsp.s.o(.text);")
            elif kind == ".bss":
                lines.append(f". += {b-a:#x};")
            else:
                lines.append(data_gap(folder, rom, region, a, b))
        start = script.index(label + "_START = .;") + len(label + "_START = .;")
        stop = script.index(label + "_END = .;", start)
        script = script[:start] + "\n        " + "\n        ".join(lines) + "\n        " + script[stop:]
    require(len(placed) == sum(map(len, meta["sections"].values())), "Unplaced resident section")
    # Keep original labels for references from split data. PROVIDE defers to real definitions.
    names = {s.name: s["st_value"] for s in syms if s["st_shndx"] in idx
             and s["st_info"]["bind"] == "STB_GLOBAL" and re.fullmatch(r"[A-Za-z_]\w*", s.name)}
    names.update({"resident_" + k: v for k, v in meta["external"].items()})
    aliases = "\n".join(f"PROVIDE({name} = {addr:#x});" for name, addr in names.items())
    ld = folder / "combined.ld"
    ld.write_text(script + "\n" + aliases + "\n")
    return ld


def verify_map(folder, meta, files):
    """Prove actual resident input addresses, widths, and alignment in the final link."""
    text = Path(files["map"]).read_text()
    inputs = re.findall(r"^ (\.\w+)\s+(0x\w+)\s+(0x\w+) (.+\.[cs]\.o)$", text, re.M)
    actual = sorted((path, kind, int(addr, 16), int(size, 16)) for kind, addr, size, path in inputs
                    if kind in KINDS and Path(path).parent == folder and int(size, 16))
    expected = sorted((str(combined_object(folder, unit)), kind, addr, size)
                      for unit, parts in meta["sections"].items() for kind, (addr, size) in parts.items())
    require(actual == expected, "Missing, duplicate or shifted resident section in combined map")
    region_fill.verify_map(text, meta)
    start = region_fill.span(meta) - DELTA
    with Path(files["image"]).open("rb") as stream:
        stream.seek(start)
        require(stream.read(region_fill.SIZE) == bytes(region_fill.SIZE), "Bad combined linker fill")


def symbols(path):
    elf = ELFFile(BytesIO(Path(path).read_bytes()))
    return {s.name: s["st_value"] for s in elf.get_section_by_name(".symtab").iter_symbols()
            if s["st_info"]["bind"] == "STB_GLOBAL"}


def check_leo_stack(ref, meta, overlays):
    """The unused stack fills one 16-byte interval before animpath."""
    subtitle_end = sum(meta["sections"]["subtitles"][".bss"])
    stack = meta["sections"]["sdk_leointerrupt"][".bss"]
    base = symbols(ref["elf"])["main_BSS_START"]
    targets = {entry[3] for unit in overlays["units"].values() for entry in unit["imports"]
               if entry[4] == "animpath"}
    require(stack == [subtitle_end, 16] and targets == {0xfff00000 + sum(stack) - base},
            "Unconfirmed leoDiskStack boundaries")


def combined(folder, ref, meta, rom, us):
    """Use one regional script and one image comparison for both source sets."""
    import region_overlays

    region = meta["region"]
    overlays = region_overlays.prepare(region, folder, rom, us)
    check_leo_stack(ref, meta, overlays)
    calls = region_calls.table(region, rom, us)
    region_calls.verify(folder, meta, overlays, calls)
    rows = attribute(ref["rows"], meta)
    rows = region_overlays.attribute(rows, overlays)
    regional.validate_rows(region, region_fill.reconcile(region, rows, reverse=True))
    c_count, asm_count, cpu_bytes = {"pal": (2825, 95, 1499936), "jpn": (2827, 98, 1496976)}[region]
    require(Counter(r["state"] for r in rows) == {"C": c_count, "assembly": asm_count, "fill": 1}
            and sum(r["size"] for r in rows if r["state"] != "fill") == cpu_bytes
            and {r["source"] for r in rows if r["state"] == "assembly"} == set(assembly.SOURCES.values()),
            f"Incomplete {region} CPU coverage")
    script = replacement_script(folder, ref, meta, rom)
    script = region_overlays.replacement_script(folder, ref, overlays, script=script)
    files, _, _ = regional.link(region, ref["work"], rom, ref["modules"], script=script,
                                target=folder / "combined", zero_based=overlays["units"])
    verify_map(folder, meta, files)
    region_overlays.verify_map(folder, overlays, files)
    return Path(files["image"])


def build(region):
    root = REGIONS / region
    rom = regional.read_rom(region)
    us = USReference(regional.read_rom("us"))
    root.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=root) as tmp:
        print(f"Splitting {region} cartridge...", flush=True)
        ref = regional.reference(region, Path(tmp) / "reference", rom)
        folder = Path(tmp) / "source"
        folder.mkdir()
        print(f"Compiling {region} sources...", flush=True)
        objects = compile_all(folder, region, rom=rom)
        meta = plan(region, objects, rom)
        check_plan(region, meta)
        check_imports(objects, meta)
        source_link(folder, meta)
        image = combined(folder, ref, meta, rom, us)
        target = ROOT / "build" / f"jfg.{region}.z64"
        image.replace(target)
        print(f"{target.relative_to(ROOT)} matches the {region.upper()} cartridge.", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("region", choices=regional.LAYOUTS)
    try:
        build(parser.parse_args().region)
    except (OSError, ValueError) as error:
        parser.error(str(error))
