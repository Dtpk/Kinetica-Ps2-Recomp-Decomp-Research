#pragma once
#include <cstdint>

namespace kd {
// Boot/entry-related wrappers (unit_0000 / unit_0011).
void init_list_node_1d7a88();    // 001000F0
void remove_list_key_1d7a88();   // 00100130
void store_global_1ffcb0(std::uint32_t value); // 0014710C

std::uint32_t entry_00100008(std::uint32_t boot_arg); // 00100008
void exit_001000e0();                                  // 001000E0
void exit_thread_001000e8(std::uint32_t status);       // 001000E8
std::uint32_t init_heap_like();                        // 00147080
std::uint32_t init_main_args(std::uint32_t argc, std::uint32_t argv); // 00147114
} // namespace kd
