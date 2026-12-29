# 001 - Boot / entry path (updated 2026-12-26)

Source: direct R5900 disassembly plus generated
`tools/ps2-native-recomp/generated/kinetica/unit_0000.cpp`,
`unit_0011.cpp`, `unit_0013.cpp`, and `unit_0032.cpp`. Syscall names and
return semantics were confirmed from
`tools/ps2-native-recomp/runtime/src/kernel.cpp`.

## Syscall IDs used by boot
| ID | Kernel name | Arguments / result |
|---:|---|---|
| `0x04` (4) | `Exit` | code in `r4`; non-returning |
| `0x23` (35) | `ExitThread` | status in `r4`; non-returning |
| `0x3C` (60) | `SetupThread` | `r4=gp`, `r5=stack`, `r6=size`, `r7=args`, `r8=root`; returns `top - 0x2A0` where `top = stack + size` (or `RamSize-0x1000` for `stack==0xFFFFFFFF`) |
| `0x3D` (61) | `SetupHeap` | `r4=start`, `r5=size`; returns `start+size` (or current stack when `size==0xFFFFFFFF`) |
| `0x64` (100) | `FlushCache` | mode in `r4`; returns 0 |

## Entry (`00100008`)
- Stores incoming `r4` at `0x001D7A80` (`lui r2,0x1d; addiu r2,r2,0x7a80;
  sw r4,0(r2)`).
- Clears 16-byte blocks starting at `0x001FFC00`. Because the generated
  loop stores first and tests `r2 < 0x0020E144` before incrementing, it
  zeroes through `0x0020E15F` (the trailing block at `0x0020E150` is
  written one extra time).
- Sets up `r4=0x002039F0` (gp), `r5=0x01FFFFF0`, `r6=0`,
  `r7=0x00200080`, `r8=0x001000E8`, `gp(r28)=r4`, then calls syscall 60
  (`SetupThread`). Runtime result: `top = 0x01FFFFF0`, `v0 = 0x01FFFD50`;
  the generated code assigns `sp = v0`.
- Calls syscall 61 (`SetupHeap`) with `r4=0x0020E144` (`0x0020E144` =
  `0x00210000-7868`) and `r5=0x00008000`; runtime result `0x00216144`.
- Calls:
  - `001CA3A0(0)` — syscall 100 `FlushCache` wrapper;
  - `00147080()` — early/global init;
  - `ei` (interrupt enable);
  - `0014710C(*(u32*)0x001D7A80 + 4)` — stores that pointer value at
    `0x001FFCB0`;
  - `00147114(argc=*(u32*)0x00200080, argv=0x00200084)`;
  - tail-jumps to `001C9D40(0)` — syscall 4 `Exit`.
- Because the BSS clear covers `0x00200080`, entry reads `argc` after
  clearing it (so it is 0 unless another init step writes it).

## Exit / thread stubs (`001000E0`, `001000E8`)
- `001000E0` (`exit_001000e0`): sets `r4=0` and tail-jumps to `001C9D40`
  (syscall 4 `Exit`).
- `001000E8` (`exit_thread_001000e8`): sets `r3=35` and executes syscall
  `ExitThread` at `0x001000EC` with status in `r4`. The generated
  fallthrough to `001000F0` is code layout only; `ExitThread` does not
  return. This function is passed as the `SetupThread` root routine.

## Early init (`00147080` `init_heap_like`)
- Calls `0014C63C` (`stack_1e7268_init`).
- Computes:
  - `end = 0x01FF0000 + 32748 = 0x01FF7FEC`;
  - raw base `(0x00010000-32512) + (0x00210000-7868) = 0x00216244`,
    rounded up to 16 bytes -> `0x00216250`;
  - `size = end - base = 0x01DE1D9C`;
  - scratch/arg2 `0x00200000-5920 = 0x001FE8E0`; arg3 = `0x40`.
- Stores `end` at `0x001FFB7C` (gp-15988) and `base` at `0x001FFB78`
  (gp-15992).
- Calls `0014C754(base, size, 0x001FE8E0, 0x40)`. Static analysis shows
  `0014C754` spans `0x0014C754..0x0014C8CC` (376 bytes; Ghidra size field
  8 is wrong), initializes block/region descriptors, and calls
  `001C3A58` (unit_0030 case 294). It is still an undecompiled boundary.
- Calls `0014D210` (`stack_1e7268_peek`), stores the result at
  `0x001FFF34` (gp-15036), and returns that result in `r2`.
- Stores hook/magic value `0x0001998D` at both `0x001C1338` and
  `0x001C1310`.

## Main-args dispatch (`00147114` `init_main_args`)
- Saves `argc=r4`, `argv=r5`.
- Calls `001BCFF0(argc, argv)`.
- Loads `g = *(u32*)0x001FFCB0` and calls `00182B5C(argc, argv, g)`.
- Calls `001838B8()`.
- After the 48-byte prologue, spills the frame-adjusted SP
  (`incoming_sp - 48`) to `0x001FFB80` (gp-15984), switches `sp` to
  `0x01FFFFF0`, then calls `00146E90`, `001824F4`, `001825BC`,
  `00182590` in order.
- Restores `sp` (including the 48-byte frame), clears `r2=0`, returns 0.
- `00146E90` spans `0x00146E90..0x00147080` (496 bytes; Ghidra size field
  4 is wrong) and remains an undecompiled boundary. Its generated body
  calls `0014D210`, `0014C934`, and `0014CD30`.

## Small linked-list helpers near `001C0A58` (verified)

See `notes/functions/001c*.md`. `001C0A58`=`list24_insert_key_only`,
`001C0AB0`=`list24_insert_key_payload`, `001C0B08`=`list24_unlink_by_key`,
`001C0B80`=`list24_remove_by_key`. `001C0A80`/`001C0AD8` are analyzed
wrappers around `001C1310` allocation + insert, not yet decompiled/verified.
These were previously mislabelled `memset_like`/`memcpy_like`; direct
disassembly shows they are fixed-layout linked-list node operations. Node
layout (24 bytes = `0x18`):

| offset | meaning (evidenced use) |
|---:|---|
| `+0x00` | cleanup flag; non-zero triggers call to `001C1338(node+0x0c)` on removal |
| `+0x04` | unused/zeroed by constructors |
| `+0x08` | key field searched by `001C0B08` |
| `+0x0c` | payload pointer/value (also set to key by `001C0AB0`) |
| `+0x10` | zeroed by constructors |
| `+0x14` | next link; global list head is at `0x00207050` |

- `001C0A58(value, node)`: sets `node+8 = value`; links `node` at head
  `0x00207050` (`node+0x14 = old_head; head = node`); zeroes
  `node+0, +4, +0xc, +0x10`; returns.
- `001C0AB0(value, node)`: same as `001C0A58`, but also sets `node+0xc = value`.
  (Entry `001000F0` calls this with `value=0x001D7A88`, `node=0x002001C8`.)
- `001C0A80(value)`: allocates `0x18` via `001C1310(size)`, then tail-calls
  `001C0A58(value, alloc)`.
- `001C0AD8(value)`: allocates `0x18` via `001C1310(size)`, then tail-calls
  `001C0AB0(value, alloc)`.
- `001C0B08(key)`: walks list at `0x00207050` comparing `node+8` to `key`;
  unlinks the matching node via the predecessor link (`head` or `predecessor+0x14`);
  if `node+0 != 0`, calls `001C1338(node+0xc)`; returns `node`. An empty list or
  missing key tail-jumps to `001C0EF0`, which loops forever
  (`001C2E30(6); 001000E0(1)`). Entry `00100130` calls this with key
  `0x001D7A88`.
- `001C0B80(key)`: calls `001C0B08(key)`, then tail-calls `001C1338(node)`.

Downstream wrappers (observed callers/callees, not yet named):
- `001C1310(size)` tail-calls `001C15A0(*(0x001ED9A4), size)`.
- `001C1338(ptr)` tail-calls `001C7ED8(*(0x001ED9A4), ptr)`.
- `001C0B08`/`001C0B80` are the only observed callers of `001C1338`.

## Notes
- `0014710C` and `00147114` are outside Ghidra's `FUN_00147080` range and
  were recovered from recomp/jal starts; see `notes/symbols.csv`.
- Boot oracle coverage (`tests/verify_boot.cpp`) compares generated units
  `0000`, `0011`, `0030`, and `0032`, with unit_0013/0020/002F boundary
  stubs, against the decompiled boot sources.
