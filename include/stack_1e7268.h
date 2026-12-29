#pragma once
#include <cstdint>

namespace kd {
// Stack buffer: base pointer 0x001FEEF8, index 0x001FEEFC, limit 0x001FEF00.
// Init: base=0x001E7268, index=limit=128. Push writes base[--index];
// pop returns base[index++]; peek checks index==limit.
void stack_1e7268_init();                    // 0014C63C
std::uint32_t stack_1e7268_peek();           // 0014D210
void stack_1e7268_push(std::uint32_t value); // 0014D2BC
std::uint32_t stack_1e7268_pop();            // 0014D2DC
} // namespace kd
