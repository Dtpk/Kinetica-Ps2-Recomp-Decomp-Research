#pragma once
#include <cstdint>

namespace kd {
// Accessors for the 32-bit field at object+0xA8 (unit_0014).
void obj_field_a8_clear(std::uint32_t obj);                 // 00151B84
std::uint32_t obj_field_a8_set_one(std::uint32_t obj);      // 00151BC0
std::uint32_t obj_field_a8_get(std::uint32_t obj);          // 00151BCC
std::uint32_t obj_field_a8_set_get_old(std::uint32_t obj,
                                       std::uint32_t value); // 00151BD4
} // namespace kd
