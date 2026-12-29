#!/usr/bin/env python3
"""Annotate notes/symbols.csv with string-xref evidence from notes/strings_xrefs.csv.

Preserves existing non-generated evidence fields (ghidra-auto, recomp-analysis,
syscall-wrapper, xrefs:*, entry notes) and rebuilds only the generated
str=/sdk-lib=/sdk-mention= fields.  SDK/library labels come from self-identifying
strings (library name, source file, or library-internal error text), not from
game-side wrapper messages that merely mention an SDK function.
"""
import collections
import csv
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SYM = ROOT / "kinetica-decomp/notes/symbols.csv"
XREF = ROOT / "kinetica-decomp/notes/strings_xrefs.csv"

# Self-identifying linked-library strings.
LIB_PATTERNS = [
    ("libdma", re.compile(r"^(sceGsSyncPath:|libdma:)")),
    ("libgraph", re.compile(r"^(sceGsDefDispEnv|sceGsPutDrawEnv)")),
    ("989snd", re.compile(r"(989snd|snd_BankLoad|snd_SendIOPCommand|RPC collision)")),
    ("libpad", re.compile(r"(libpad:|libpad\.a|padman\.irx)")),
    ("libcdvd", re.compile(r"^(Libcdvd bind err|sceCdCbfunc|sceCdStRead)")),
    ("libmc", re.compile(r"(libmc: |libmc:$|mcman\.irx|mcserv\.irx|bind error libmc)")),
    ("libmpeg", re.compile(r"^\[MPEG ERROR\]")),
]

# Game-side code that only mentions an SDK call/string; keep status/todo, record the mention.
MENTION_PATTERNS = [
    ("libcdvd", re.compile(r"sceCd[A-Z]|sceLseek")),
    ("libmpeg", re.compile(r"sceMpeg[A-Z]")),
    ("libgraph", re.compile(r"GSHandler|sceGs[A-Z]")),
    ("libdma", re.compile(r"sceDma|sceGs[A-Z]")),
    ("libpad", re.compile(r"libpad|scePad")),
]

GENERATED_PREFIXES = ("str=", "sdk-lib=", "sdk-mention=")


def clean_str(s, maxlen=160):
    s = s.replace("\\", "\\\\").replace("\n", "\\n").replace("\r", "\\r").replace(";", ",").strip()
    return s[:maxlen]


def main():
    rows = list(csv.DictReader(SYM.open(newline="")))
    by_func = collections.defaultdict(list)
    for r in csv.DictReader(XREF.open(newline="")):
        by_func[r["func_addr"]].append(r)

    counts = collections.Counter()
    for r in rows:
        parts = [p for p in r["evidence"].split(";")
                 if p and not p.startswith(GENERATED_PREFIXES)]
        refs = by_func.get(r["addr"], [])
        if refs:
            uniq = []
            for x in refs:
                if x["string"] not in uniq:
                    uniq.append(x["string"])
            first = clean_str(uniq[0])
            parts.append(f"str={first} (+{len(uniq)-1})" if len(uniq) > 1 else f"str={first}")

            lib_hits = []
            for label, rx in LIB_PATTERNS:
                hits = [s for s in uniq if rx.search(s)]
                if hits:
                    lib_hits.append((label, hits[0]))
            if lib_hits:
                if r["status"] == "todo":
                    r["status"] = "sdk-lib"
                label, sample = lib_hits[0]
                parts.append(f'sdk-lib={label}:"{clean_str(sample)}"')
            else:
                for label, rx in MENTION_PATTERNS:
                    hits = [s for s in uniq if rx.search(s)]
                    if hits:
                        parts.append(f'sdk-mention={label}:"{clean_str(hits[0])}"')
                        break
        r["evidence"] = ";".join(parts)
        counts[r["status"]] += 1

    with SYM.open("w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=["addr", "name", "size", "status", "evidence"], lineterminator="\n")
        w.writeheader()
        w.writerows(rows)
    print("updated", len(rows), dict(counts))


if __name__ == "__main__":
    main()
