#pragma once
#include <cstdint>

namespace kd {
// 0014CB30: old = obj->[0x14]; obj->[0x14] = next; next->[0] = old.
void splice_node_14_to_0(std::uint32_t obj, std::uint32_t next);
} // namespace kd
