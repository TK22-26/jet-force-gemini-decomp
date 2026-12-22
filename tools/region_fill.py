"""Reconcile the linker reservation between osGetCount and osRecvMesg.

US explicitly advances by 0x40 here. Japan labels that interval separately.
PAL extraction includes it in the preceding row, whose function ends after
12 bytes. Keep the full raw identities and prove an exact inverse mapping.
"""
import re

from regional import digest, require

COUNT = {"pal": 0x80096b30, "jpn": 0x80096780}
DELTA = 0x80000400 - 0x1000
TEXT = "49439260d2ea325fd9d1049a302274c512c90775bbc3751b54513b65152f01ae"
PAL_ROW = "624dc4b7cb4f9f02df22799c1d503ce71718d7eeec012fc5435f6e9a48e6aea9"
SIZE = 0x40


def records(region):
    start = COUNT[region]
    count = dict(module=".main", address=start, rom=start - DELTA, size=16, name="osGetCount",
                 source="libultra/src/os/getcount.s", state="assembly", sha256=TEXT)
    gap = dict(module=".main", address=start + 16, rom=start + 16 - DELTA, size=SIZE,
               name="func_80096790_97390" if region == "jpn" else "pad97740",
               source="combined.ld", state="fill", sha256=digest(bytes(SIZE)))
    if region == "pal":
        raw = [dict(count, name="func_80096B30_97730", source="asm_pal/97730.s", state="fallback",
                    size=16 + SIZE, sha256=PAL_ROW)]
    else:
        raw = [dict(count, source="asm_jpn/libultra/getcount.o.s", state="fallback"),
               dict(gap, source="asm_jpn/97390.s", state="fallback")]
    return raw, [count, gap]


def reconcile(region, rows, *, reverse=False):
    """Only the pinned raw interval may be split. Never infer fills by zero scanning."""
    raw, linked = records(region)
    expected, replacement = (linked, raw) if reverse else (raw, linked)
    start = COUNT[region]
    positions = [i for i, row in enumerate(rows) if row["module"] == ".main" and
                 row["address"] < start + 16 + SIZE and start < row["address"] + row["size"]]
    require(positions and positions == list(range(positions[0], positions[0] + len(expected))) and
            [rows[i] for i in positions] == expected, "Changed osGetCount or linker fill boundary")
    require([r for r in rows if r["state"] == "fill"] == ([linked[1]] if reverse else []),
            "Unexpected linker fill")
    if not reverse:
        # Attribution must still establish the assembly input's complete extent.
        replacement[0] = dict(raw[0], size=16, sha256=TEXT)
    return rows[:positions[0]] + replacement + rows[positions[-1] + 1:]


def span(meta):
    region = meta["region"]
    start = COUNT[region]
    require(meta["sections"]["asm_getcount"][".text"] == [start, 16] and
            meta["functions"]["asm_getcount"] == {"osGetCount": [start, 12]} and
            meta["hashes"]["asm_getcount"][".text"] == TEXT and
            meta["sections"]["sdk_recvmesg"][".text"][0] == start + 16 + SIZE,
            "Changed osGetCount or osRecvMesg extent")
    return start + 16


def verify_map(text, meta):
    start = span(meta)
    items = [(int(a, 16), int(n, 16)) for a, n in
             re.findall(r"^ \*fill\*\s+(0x\w+)\s+(0x\w+)", text, re.M)]
    require([(a, n) for a, n in items if a < start + SIZE and a + n > start] == [(start, SIZE)],
            "Missing, overlapping or displaced linker fill")
