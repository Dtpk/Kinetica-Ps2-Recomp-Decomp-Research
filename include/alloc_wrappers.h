#pragma once
#include <cstdint>

namespace kd {
// 001C0FF0: returns *(u32*)0x001ED9A4.
std::uint32_t load_global_1ed9a4();

// 001C1338: r4 = *(u32*)0x001ED9A4, r5 = ptr; tail-calls 001C7ED8.
void thunk_001c7ed8(std::uint32_t ptr);
} // namespace kd
