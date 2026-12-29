#!/usr/bin/env python3
"""Regenerate notes/strings_xrefs.csv (and summary md) from the CFG ref scanner.

The scanner (analysis/tools/refscan) emits resolved data/string address
references from R5900 code using CFG constant propagation.  This script:
  * keeps immediate address-forming ops (Addiu/Ori/...) whose target lies in a
    data section and starts a printable C string;
  * keeps resolved memory effective addresses (loads/stores) that point at the
    start of a printable C string (e.g. a record-table pointer computed with
    Addu and then read with Lb);
  * deliberately does NOT treat arbitrary register ALU results as references:
    constant propagation through `lui` sees high-half values such as 0x1f0000,
    which are not complete addresses and would create false string hits.
  * maps the reference instruction to the canonical function list
    (notes/symbols.csv, which includes function starts recovered from the
    static recomp's analysis).
"""
import bisect
import csv
import re
import subprocess
import sys
import tempfile
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ELF = ROOT / "tools/ps2-native-recomp/games/kinetica/disc/SCUS_971.32"
SCANNER = ROOT / "analysis/tools/refscan"
FUNCS_TXT = ROOT / "analysis/ghidra/functions.txt"
SYMBOLS = ROOT / "kinetica-decomp/notes/symbols.csv"
OUT_CSV = ROOT / "kinetica-decomp/notes/strings_xrefs.csv"
OUT_MD = ROOT / "kinetica-decomp/notes/strings_xrefs.md"

DATA_SECTIONS = [
    (".data", 0x1D7A80, 0x1EDE5C),
    (".rodata", 0x1EDE80, 0x1FBA00),
    (".lit4", 0x1FBA00, 0x1FC064),
    (".sdata", 0x1FC080, 0x1FFBC4),
]
IMM_OPS = {"Addiu", "Addi", "Daddiu", "Daddi", "Ori", "Andi", "Xori"}


def read_elf(path):
    raw = path.read_bytes()

    # The single PT_LOAD/file layout used by this ELF: VA - 0xff000 = file offset.
    def get(va, n):
        off = va - 0xFF000
        return raw[off:off + n]

    return raw, get


def section_of(va):
    for name, lo, hi in DATA_SECTIONS:
        if lo <= va < hi:
            return name
    return None


def cstr_at(get, va, maxlen=512):
    b = get(va, maxlen)
    end = b.find(b"\x00")
    if end < 4:
        return None
    s = b[:end]
    if not all((0x20 <= c <= 0x7E) or c in (9, 10, 13) for c in s):
        return None
    return s.decode("latin1")


def load_symbols():
    rows = []
    with SYMBOLS.open(newline="") as f:
        for r in csv.DictReader(f):
            rows.append((int(r["addr"], 16), r["name"], int(r["size"])))
    rows.sort()
    return rows


def run_scanner():
    with tempfile.TemporaryDirectory() as td:
        refs = Path(td) / "refs.tsv"
        entries = Path(td) / "entries.txt"
        if not SCANNER.exists():
            raise SystemExit(f"missing scanner binary: {SCANNER}")
        subprocess.run([str(SCANNER), str(ELF), str(refs), str(FUNCS_TXT), str(entries)], check=True)
        return refs.read_text().splitlines()


def main():
    raw, get = read_elf(ELF)
    syms = load_symbols()
    starts = [a for a, _, _ in syms]

    def func_of(pc):
        i = bisect.bisect_right(starts, pc) - 1
        if i < 0:
            return (0, "?")
        return (syms[i][0], syms[i][1])

    if len(sys.argv) > 1:
        lines = Path(sys.argv[1]).read_text().splitlines()
    else:
        lines = run_scanner()

    # First pass: find immediate reference targets that are C strings.
    parsed = []
    imm_targets = set()
    for line in lines:
        parts = line.split("\t")
        if len(parts) != 4:
            continue
        src, kind, tgt, op = parts
        if kind not in ("addr", "mem"):
            continue
        pc = int(src, 16)
        t = int(tgt, 16)
        sec = section_of(t)
        if not sec:
            continue
        s = cstr_at(get, t)
        if not s:
            continue
        parsed.append((pc, t, sec, op, s, kind))
        if kind == "addr" and op in IMM_OPS:
            imm_targets.add(t)

    rows = []
    seen = set()
    for pc, t, sec, op, s, kind in parsed:
        if kind == "addr" and op in IMM_OPS:
            pass
        elif kind == "mem":
            pass
        else:
            continue
        fa, fn = func_of(pc)
        key = (t, fa, pc)
        if key in seen:
            continue
        seen.add(key)
        rows.append({
            "str_addr": f"{t:08x}",
            "string": s,
            "func_addr": f"{fa:08x}",
            "func_name": fn,
            "ref_pc": f"{pc:08x}",
            "section": sec,
        })

    rows.sort(key=lambda r: (int(r["str_addr"], 16), int(r["ref_pc"], 16)))

    with OUT_CSV.open("w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=["str_addr", "string", "func_addr", "func_name", "ref_pc"], lineterminator="\n")
        w.writeheader()
        for r in rows:
            w.writerow({k: r[k] for k in w.fieldnames})

    funcs = defaultdict(list)
    strings = defaultdict(list)
    secs = Counter()
    for r in rows:
        funcs[(r["func_addr"], r["func_name"])].append(r)
        strings[r["str_addr"]].append(r)
        secs[r["section"]] += 1

    # Self-identifying library strings only.  Game-side wrappers that merely
    # mention an SDK call in an error string are not marked as library code.
    sdk_groups = [
        ("libdma", [r"libdma:", r"sceGsSyncPath:"]),
        ("libgraph / GIF / GS", [r"sceGs[A-Z]", r"sceGif[A-Z]", r"GIF_STAT", r"libgraph"]),
        ("989snd", [r"989snd", r"snd_BankLoad", r"snd_SendIOPCommand", r"RPC collision"]),
        ("libpad", [r"libpad:", r"libpad\.a", r"padman\.irx"]),
        ("libcdvd", [r"^(Libcdvd bind err|libcdvd|sceCdCbfunc|sceCdStRead)"]),
        ("libmc", [r"libmc:", r"libmc ", r"mcman\.irx", r"mcserv\.irx"]),
        ("libmpeg / ipu", [r"^\[MPEG ERROR\]"]),
        ("libkernl", [r"PsIIlib"]),
    ]

    L = []
    L.append("# String -> xref -> function map (regenerated)\n")
    L.append("Source: `analysis/tools/refscan` (CFG constant propagation over the R5900 decoder) + ELF printable strings. Included: immediate address-forming ops (`Addiu/Ori/...`) and resolved memory effective addresses (`Lb/Lw/Sw/...`) whose target starts a printable C string. Register-ALU constant results alone are excluded because `lui` high-half values (e.g. `0x1f0000`) are not complete pointers.\n")
    L.append("Output table: `notes/strings_xrefs.csv` (`str_addr,string,func_addr,func_name,ref_pc`).\n")
    L.append("Regenerate with: `python3 kinetica-decomp/scripts/gen_string_xrefs.py` (optionally pass a saved refs TSV).\n")
    L.append("## Coverage summary\n")
    L.append(f"- {len(rows)} string xref rows")
    L.append(f"- {len(strings)} unique string addresses")
    L.append(f"- {len(funcs)} unique referencing functions")
    L.append("- section split: " + ", ".join(f"{k}={v}" for k, v in sorted(secs.items())))
    L.append("- limitation: references reached only through data pointer tables / loaded pointers are not included; the scanner resolves direct address formation and copies through known register constants.\n")

    L.append("## Top functions by string reference count\n")
    L.append("| func | name | refs | sample strings |")
    L.append("|---|---|---:|---|")
    for (fa, fn), rs in sorted(funcs.items(), key=lambda kv: (-len(kv[1]), int(kv[0][0], 16)))[:40]:
        samples = []
        for r in rs:
            s = r["string"].replace("\n", "\\n").replace("\r", "\\r").replace("|", "\\|")
            if s not in samples:
                samples.append(s)
            if len(samples) >= 4:
                break
        samp = "; ".join(samples)
        if len(samp) > 180:
            samp = samp[:177] + "..."
        L.append(f"| `{fa}` | {fn} | {len(rs)} | {samp} |")
    L.append("")

    L.append("## Library self-identifying string signatures\n")
    for label, kws in sdk_groups:
        rx = re.compile("|".join(kws))
        entries = []
        for (fa, fn), rs in funcs.items():
            hits = []
            for r in rs:
                if rx.search(r["string"]):
                    hits.append(r["string"])
            if hits:
                entries.append((int(fa, 16), fa, fn, sorted(set(hits))))
        if not entries:
            continue
        L.append(f"### {label}\n")
        for _, fa, fn, strs in sorted(entries):
            def clean(s):
                return s.replace("\n", "\\n").replace("\r", "\\r")
            sample = "; ".join(clean(s) for s in strs[:4])
            if len(strs) > 4:
                sample += f" (+{len(strs)-4} more)"
            L.append(f"- `{fa}` {fn}: {sample}")
        L.append("")

    L.append("## Notes / provenance\n")
    L.append("- Replaces the earlier `strings_xrefs.csv` generated with a low-16-bit matching heuristic; that heuristic produced false positives (e.g. `0x10001c` was mapped to `0x1efc00` although the code computes `0x1ffc00`).")
    L.append("- `0x1ede24` / `0x1fb0e0` style references point inside larger data/string blocks (e.g. `2140` inside `PsIIlibkernl2140`); the CSV records the exact referenced address and the NUL-terminated bytes from there.")
    L.append("- Function mapping uses `notes/symbols.csv`, including the extra function starts recovered from the recomp analyser that the Ghidra export missed.")
    L.append("- The `Library self-identifying string signatures` table lists functions whose strings identify a linked PS2 library. Game code that only mentions an SDK function in an error/debug message remains game code (see `notes/002-sdk-boundaries.md`).")
    OUT_MD.write_text("\n".join(L) + "\n")

    print(f"wrote {OUT_CSV} ({len(rows)} rows), {OUT_MD}")


if __name__ == "__main__":
    main()
