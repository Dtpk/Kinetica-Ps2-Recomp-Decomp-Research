# Kinetica Decomp Checklist

Status legend: `[ ]` todo, `[~]` in progress, `[x]` done, `[!]` blocked (note why)

## Phase 0 — Setup / baseline (resume-safe)
- [x] Create `kinetica-decomp/` workspace + notes/src/include/scripts
- [x] Confirm oracle runs (static recomp builds/runs) — see `tools/ps2-native-recomp/`
- [x] Baseline ELF facts recorded (`analysis/ghidra_basic_dump.txt`)
- [x] Ghidra headless export of function list (`analysis/ghidra/functions.txt`, 2886 funcs)
- [x] Build a working symbol map format (`notes/symbols.csv`: addr,name,size,status,evidence) + `scripts/lookup_addr.py`
- [x] Identify entrypoint + boot/init path (start at `entry` 00100008; see `notes/001-boot-path.md`)
- [x] Identify SDK/library boundaries (initial) — syscall wrappers marked in symbols.csv; strings in `notes/002-sdk-boundaries.md`

> Oracle rule: for every named/decompiled function, cross-check against static recomp (`tools/ps2-native-recomp/generated/kinetica/` + run with `build/native-kinetica/ps2run --trace-* / hooks`) before marking verified.

## Phase 1 — Triage & naming (low-risk)
- [x] Import function list into tracking (CSV/JSON) with status fields (`notes/symbols.csv`)
- [x] Label obvious SDK/stub funcs by string/xref signature (no behavior guess)
  — 36 `sdk-lib` + 54 game-side `sdk-wrapper`/`sdk-mention` rows; see `notes/002-sdk-boundaries.md`
- [x] Map strings -> xrefs -> functions (produce `notes/strings_xrefs.md`)
  — 1311 rows / 1117 strings / 234 functions (`scripts/gen_string_xrefs.py`)
- [x] Pick first small, leaf, high-confidence subsystem
  — 24-byte linked-list helpers (`001C0A58`/`001C0AB0`/`001C0B08`/`001C0B80`),
  allocator wrappers (`001C0FF0`/`001C1338`), and small stack/field/table helpers

## Phase 2 — Function-by-function decomp (oracle-verified)
- [x] Establish per-function template (signature, ps2 addr, evidence, oracle check)
  — `notes/TEMPLATE.md`, `notes/functions/*.md`, `src/` + `include/`
- [x] Decompile + name 1st function; verify against recomp
  — `001C0A58 list24_insert_key_only` (see `notes/functions/001c0a58.md`)
- [x] Decompile + name 5 functions
- [x] Decompile + name 25 functions — 118 oracle-verified (`notes/symbols.csv` `status=verified`)
- [x] Set up automated compare/hook workflow (scripted)
  — `scripts/gen_verify_support.py` generates `tests/generated_case_map.hpp` +
  weak `gen_unit_stubs.cpp`; `scripts/run_verify.sh` compiles each
  `tests/verify_*.cpp` against generated recomp units + decompiled sources

## Phase 3 — Subsystems
- [x] Boot / init / main loop — entry `00100008`, exit wrappers
  `001000E0`/`001000E8`, boot list wrappers `001000F0`/`00100130`, early
  init `00147080`, global store `0014710C`, and main dispatch `00147114`
  verified against recompiled units; opaque boot boundaries `0014C754` and
  `00146E90` traced/stubbed and documented
- [x] File I/O / WAD loading — 87 oracle-verified functions: complete VFS
  interface in `unit_0021` (84 functions, `00184488`..`00186AA8`: leaves,
  wrappers, init/pool helpers, linked-list helpers, file-entry builders, tree
  and path traversal, create/link/delete/refresh, status formatting, demo-tree
  initializer, and per-frame object update) plus WAD helpers in
  `src/wad_helpers.cpp` (`0012F448` level path helper, `001302EC` level WAD
  loader, `00132EA4` `DB_WAD` check)
- [ ] Renderer/GIF/GS path — split because this is larger than File I/O/WAD
  (rough estimate ~100–200 game functions plus SDK boundary mapping):
  - [ ] SDK graphics boundaries + GS/GIF/DMA2 primitives — **small/medium**
    (~20–40 game functions; map/classify the 19 remaining `todo` functions in
    `0x1AAA04..0x1AC7B8` as `libgraph`/`libdma` boundaries, add deterministic
    boundary stubs, and decompile the direct GS/GIF/DMA-channel-2 register
    helpers and packet/DMA submission primitives)
  - [ ] GS/display-env/frame path — **medium** (~30–60 game functions;
    display/draw-env setup, `GSHandler` `001870F0`, and frame setup around
    `0018747C`, `00181A20`, `00181EDC`, plus viewport/fog/skybox/camera
    setup; include adjacent 3D vector math helpers `00186B14`/`00186DC0` if
    they belong here)
  - [ ] Materials/prims/textures/sheets — **large** (~50–100 game functions;
    `MAT_TexturedDMA`/`MAT_GouraudDMA`, trail/skid/shadow materials, sheet/
    particle/model primitive and texture submission paths)
- [ ] VU0/VU1/microprogram interface
- [ ] Audio (989snd/streams)
- [ ] Input/pad/camera
- [ ] Game logic (bikes/physics/modes)

## Blockers / notes
- ELF is stripped (no symbols) — names must be evidence-based.
- Ghidra 12.2 requires JDK 25; headless works with `JAVA_HOME_OVERRIDE` set.
- VU/microcode and WAD formats may be hard; treat as separate tracks.
- Current oracle status: 231/231 checks pass across `verify_unit_0030` (9),
  `verify_boot` (9), `verify_helpers` (21), and `verify_fileio` (192);
  118 functions verified total.
- Renderer/GIF/GS size labels are estimates from the generated call graph and
  hardware-register/xref scan, not a fixed scope; `VU0/VU1/microprogram` and
  IPU/movie DMA code are separate and excluded from the renderer sub-checkboxes.
- Renderer oracle work will need explicit handling/tracing for GS/GIF/DMA
  register and packet side effects in addition to normal RAM comparison.
- File I/O / WAD status: complete for the tracked VFS/WAD loading scope;
  all `unit_0021` VFS methods and `0012F448`/`001302EC`/`00132EA4` are
  decompiled and oracle-verified via `tests/verify_fileio.cpp`. `00186B14`
  and `00186DC0` (adjacent in `unit_0021`) are 3D vector math helpers (FPU
  subtract/rsqrt/cross operations), not VFS, and remain out of this checkbox;
  `001842E4` is likewise non-VFS/UI. Remaining WAD/frontend entrypoints
  (e.g. `0012F6AC` boot.WAD, `0012FA68` frontend.WAD) are later game/boot-flow
  work rather than file-system primitives. Allocator paths
  `001C0A80`/`001C0AD8`/`001C1310` and boot boundaries `0014C754`/`00146E90`
  remain documented/traced boundaries.
- Allocation path `001C0A80`/`001C0AD8`/`001C1310` still deferred until
  allocator state/implementation is understood. Boot boundary `0014C754`
  (region/block descriptor init) and its internal `001C3A58` call remain
  undecompiled; `00146E90` (heap reserve init) remains undecompiled after
  accounting for its call from `00147114`.
