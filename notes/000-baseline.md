# 000 - Baseline (2026-12-23)

## What we know
- Game: Kinetica (PS2, NTSC, `SCUS_971.32`).
- ELF: MIPS R5900, 32-bit LSB, stripped, entry 0x100008, .text 0xd0970 (0x00100000), single LOAD segment.
- 2886 functions detected by Ghidra headless auto-analysis.
- Static recomp oracle exists and runs (headless reached frame limit; opens movies/IOP modules).

## Evidence paths
- ELF/ISO: `tools/ps2-native-recomp/games/kinetica/disc/SCUS_971.32`, `../kinetica.iso`
- Recomp: `tools/ps2-native-recomp/build/native-kinetica/ps2run`
- Generated C++: `tools/ps2-native-recomp/generated/kinetica/`
- Ghidra export: `analysis/ghidra/functions.txt`
- ELF dump: `analysis/ghidra_basic_dump.txt`

## Next
- Build symbol-tracking file and start with entry/boot-path mapping.
