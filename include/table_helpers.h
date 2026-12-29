#pragma once
#include <cstdint>

namespace kd {
// Address/index helpers (unit_000A, around 0x0012B738..0x0012B7B8).
std::uint32_t table_20aae8_record_stride(std::uint32_t index); // 0012B738
std::uint32_t table_20ade0_entry_ptr(std::uint32_t index);     // 0012B760
std::uint32_t table_1de930_entry_ptr(std::uint32_t index);     // 0012B78C
std::uint32_t table_1dee98_load(std::uint32_t index);          // 0012B7B8
} // namespace kd
