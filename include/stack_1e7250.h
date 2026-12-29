#pragma once
#include <cstdint>

namespace kd {
// Fixed array at 0x001E7250 with element count at 0x001FEBB0.
void stack_1e7250_push(std::uint32_t value); // 0013FCCC
std::uint32_t stack_1e7250_pop();            // 0013FCF0
std::uint32_t stack_1e7250_nonempty();       // 0013FD14

// 0013FD20: reset globals 0x001FEB98..0x001FEBB0.
void reset_globals_1feb98_1febb0();
} // namespace kd
