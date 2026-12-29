# File I/O / WAD loading (complete)

## Status
- 87 functions verified against the static recomp oracle in
  `tests/verify_fileio.cpp` (unit_0021 VFS and unit_000C/000B WAD helpers).
- Full suite `scripts/run_verify.sh`: **231/231 checks pass**
  (`verify_fileio` 192, `verify_helpers` 21, `verify_boot` 9,
  `verify_unit_0030` 9).
- `notes/symbols.csv`: 3202 rows — `verified=118`, `todo=2994`,
  `sdk-wrapper=54`, `sdk-lib=36`. All 87 File I/O/WAD rows carry names,
  unit/case evidence, decompiled source path, and oracle test references.

## VFS interface (`unit_0021`, 84 functions in `src/vfs_helpers.cpp`)
- Flag/no-op leaves: `00184FC4`, `00184FD4`, `00184FFC`, `0018500C`.
- Name buffers: `00185014`, `00185038`, `0018505C`.
- String-tagged wrappers: `00185088` change directory, `001850C4` make
  directory, `00185100` store global `0x001FFBC0`, `00185110`/`0018516C`/
  `001851D8` create file/p1, `00185254` execute, `00185290` lookup wrapper,
  `001852B8`/`001852F8` delete, `00185318` symlink (`"(%s) -> (%s)"`),
  `00185388` delete group, `001853D8` get tweak pointer.
- Init/pools/node setup: `00184A14`, `00184A34`, `00184AFC`, `00184B5C`,
  `00184D2C`, `00184D88`, `00184DBC`, `00184E7C`, `00184EE4`, `00184F34`.
- File-entry builders (`00184488`..`00184998`):
  - `00184488` type-0 entry, `00184540` type-2 entry, `001845FC` type-1 entry
    (`001C2FC0("%s/%s")` path formatting, `0014CD30` allocation, field/vtable
    init, `00185110` registration).
  - `001846B8`/`0018471C` 52-byte entry, `00184758`/`0018477C` name copy,
    `00184798`/`0018483C`/`001848E4`/`00184928` table-backed entries,
    `00184960` selected-name copy, `00184998` name bind/search.
- Linked-list helpers: `0018674C` append, `00186778` remove,
  `001867C8` clear, `001868D8` find-by-name, `00186930` find-by-meta,
  `00186968` contains.
- Tree/path helpers: `00185A70`, `00185A9C`, `00185C2C`, `00185C54`,
  `00185414`, `001854D0`, `00185578`, `001855B8`, `0018563C`, `00185730`,
  `00185780`, `00185AC4`, `00185BA4`, `00185CA0`, `00185D54`, `00185DC8`,
  `00185E44`, `00185F6C`, `00185FC4`, `0018605C`, `00186100`, `001861B0`,
  `0018627C`, `001862F4`, `00186310`, `00186348`, `001863A0`, `001863E0`,
  `00186498`, `00186548`, `00186814`, `00186998`, `001869EC`, `00186AA8`.
- Demo tree initializer `00185800`: allocates root object, builds
  `/System`/`/Artist`/`/Projects`/`/System/Resource` directories, Performance
  toggle/profile files, Model_Viewer Fog registration, resource-name loop via
  `001C2FC0("/System/Resource/%s")`, two symlinks, and clears `0x001FFBC0`.

## WAD helpers (`src/wad_helpers.cpp`, 3 functions)
- `0012F448` `wad_load_level_file_helper` (`unit_000B` case 113): formats
  `"WAD/level_%02d.wad"` (`0x001F05D8`) into its 176-byte frame, opens with
  `00182D9C(handle,buf,1)`, closes/returns 1 on success or closes/returns 0 on
  failure.
- `001302EC` `wad_load_level_wads` (`unit_000C` case 28): calls `00132D30`,
  updates loading globals, formats `"WAD/level_%02d.WAD"` (`0x001F0638`), adds
  level/`bikes.WAD`/HUD paths to the WAD manager list, selects HUD 1p/2ph/2pv
  from flags `0x001FFD7C`/`0x001FFE00`, computes swapped loading index modulo
  11, calls callback from table hierarchy at `0x0020B380`, calls
  `0010B2A8("Loading")`, opens each list path with
  `00182D9C`/`00182D4C`/`00182DF0` accumulating sizes into `obj+136`, and
  updates `0x001FCD8C`/`0x001FFE04`/`0x001FFE08`/`0x001FE81C` and
  `obj+132`/`obj+140`.
- `00132EA4` `wad_check_db_wad` (`unit_000C` case 425): calls
  `00168390(ld32(0x0020B370))`, loads lookup array pointer/index from
  gp-relative `0x001FF5F0`/`0x001FF5F4`, queries
  `0017EF54(array[index], "DB_WAD")`, and when found calls `001326AC` and
  `0013288C` then returns `vfs_change_directory("/Projects/Dynamo")`; returns
  0 when absent.

## Verification coverage
- `tests/verify_fileio.cpp` declares `// @units: 0021 000C 000B` and
  `// @unit-impl: 0021 000C`, running 192 oracle cases with generated-unit
  comparison of return values, semantic memory ranges, and ordered boundary
  traces. Same-unit dispatchers (`gen::unit_0021`, `gen::unit_000C`) send
  decompiled entries to `unit_XXXX_impl` and keep undecompiled boundaries
  traced; cross-unit dispatchers cover unit_0002/0019/001A/001F and unit_0020
  helpers.
- Coverage includes: all VFS leaf/wrapper argument/return paths; entry builder
  types, table loops, bind/search edge cases; list/tree insert/remove/clear;
  path parsing leading slash/multi-component/missing/zero parse; node
  release/destroy flags and recursion; status labels for tags 0..4; demo tree
  resource loop and symlinks; frame update flags/decay/clamp; WAD level loader
  swapped/non-swapped, HUD choices, preexisting list, callback, opening and
  accumulation; DB_WAD missing/found; level file helper success/failure.

## Out of scope / noted boundaries
- `00186B14` and `00186DC0` are adjacent unit_0021 functions but implement 3D
  vector math (FPU sub/rsqrt/cross/normalize), not VFS; left `todo`.
- `001842E4` is non-VFS/UI adjacent helper; left `todo`.
- Remaining WAD/frontend entrypoints (`0012F6AC` boot.WAD, `0012FA68`
  frontend.WAD, HUD/mode wrappers) belong to later game/boot-flow work.
- Allocator internals `001C0A80`/`001C0AD8`/`001C1310` and boot boundaries
  `0014C754`/`00146E90` remain documented/traced boundaries with
  deterministic test stubs.
