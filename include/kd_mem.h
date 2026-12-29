#pragma once
#include <cstdint>

// Memory and external-call boundary used by decompiled game code.
// The verification harness supplies these; on PS2 they map to EE RAM addresses.
namespace kd {
std::uint8_t ld8(std::uint32_t addr);
void st8(std::uint32_t addr, std::uint8_t value);
std::uint16_t ld16(std::uint32_t addr);
void st16(std::uint32_t addr, std::uint16_t value);
std::uint32_t ld32(std::uint32_t addr);
void st32(std::uint32_t addr, std::uint32_t value);

// Simulated EE stack pointer (r29) for routines that spill or switch it.
std::uint32_t get_sp();
void set_sp(std::uint32_t sp);

// Entry interrupt-enable boundary (EI).
void enable_interrupts();

// Raw EE syscall boundaries; names follow the ps2-native-recomp runtime kernel.
std::uint32_t syscall_setup_thread(std::uint32_t gp, std::uint32_t stack,
                                   std::uint32_t size, std::uint32_t args,
                                   std::uint32_t root);
void syscall_setup_heap(std::uint32_t start, std::uint32_t size);
void syscall_flush_cache(std::uint32_t mode);
void syscall_exit(std::uint32_t code);
void syscall_exit_thread(std::uint32_t status);

// External function boundaries not yet decompiled (kept as address names).
void call_0014c754(std::uint32_t base, std::uint32_t size, std::uint32_t arg2,
                   std::uint32_t arg3);
void call_00146e90();
void call_001bcff0(std::uint32_t argc, std::uint32_t argv);
void call_00182b5c(std::uint32_t argc, std::uint32_t argv, std::uint32_t arg3);
void call_001838b8();
void call_001824f4();
void call_001825bc();
void call_00182590();
void call_001c7ed8(std::uint32_t handle, std::uint32_t ptr);
[[noreturn]] void trap_001c0ef0();

// File I/O / WAD boundaries.
std::uint32_t call_001c2fc0(std::uint32_t dst, std::uint32_t fmt, ...);
std::uint32_t call_001c3654(std::uint32_t dst, std::uint32_t src);
std::uint32_t call_0014c594(std::uint32_t size);
std::uint32_t call_0014c5c8(std::uint32_t ptr);
std::uint32_t call_00182860(std::uint32_t ptr, std::uint32_t name);
std::uint32_t call_00182d9c(std::uint32_t handle, std::uint32_t path,
                            std::uint32_t mode);
std::uint32_t call_00182df0(std::uint32_t handle);
std::uint32_t call_00182d4c(std::uint32_t handle);
std::uint32_t call_00132d30();
std::uint32_t call_0010b2a8(std::uint32_t arg);
std::uint32_t call_00164760(std::uint32_t arg);
std::uint32_t call_001326ac();
std::uint32_t call_0013288c();
std::uint32_t call_00168390(std::uint32_t arg);
std::uint32_t call_0017ef54(std::uint32_t ptr, std::uint32_t name);

// Allocator / pool manager boundaries (unit_0013 and unit_0030).
std::uint32_t call_0014d210();
std::uint32_t call_0014c934(std::uint32_t alloc, std::uint32_t elem,
                            std::uint32_t limit1, std::uint32_t limit2,
                            std::uint32_t flags);
void call_0014d2bc(std::uint32_t arg);
std::uint32_t call_0014d2dc();
std::uint32_t call_0014cd30(std::uint32_t arena, std::uint32_t size,
                            std::uint32_t align);
void call_0014d238(std::uint32_t arg);
std::uint32_t call_0014ca24(std::uint32_t pool);
std::uint32_t call_0014cb30(std::uint32_t pool, std::uint32_t arg);
std::uint32_t call_0014cc5c(std::uint32_t arg);
std::uint32_t call_001c3768(std::uint32_t arg);
std::uint32_t call_001c3510(std::uint32_t a, std::uint32_t b);
std::uint32_t call_001c3a58(std::uint32_t a, std::uint32_t b, std::uint32_t c);
std::uint32_t call_00182754(std::uint32_t a, std::uint32_t b);
std::uint32_t call_00191650(std::uint32_t meta, std::uint32_t flags);
std::uint32_t call_00191660(std::uint32_t obj);
std::uint32_t call_001418a4(std::uint32_t a, std::uint32_t b);
std::uint32_t call_00183ae8(std::uint32_t obj);
std::uint32_t call_00183b14(std::uint32_t obj);
std::uint32_t call_vfs_meta_fn(std::uint32_t fn, std::uint32_t a0,
                               std::uint32_t a1, std::uint32_t a2);
std::uint32_t call_vfs_node_callback(std::uint32_t fn, std::uint32_t a0,
                                     std::uint32_t a1, std::uint32_t a2);
} // namespace kd
