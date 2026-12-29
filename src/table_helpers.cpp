#include "table_helpers.h"
#include "kd_mem.h"

namespace kd {

// 0012B738: return *(u32*)(0x20AAE8 + index*4) * 0x1C0 + *(u32*)(0x001FC8FC).
std::uint32_t table_20aae8_record_stride(std::uint32_t index) {
    std::uint32_t table = ld32(0x0020AAE8u + (index << 2));
    std::uint32_t base = ld32(0x001FC8FCu);
    return base + table * 0x1C0u;
}

// 0012B760: return 0x20ADE0 + index*8.
std::uint32_t table_20ade0_entry_ptr(std::uint32_t index) {
    return 0x0020ADE0u + (index << 3);
}

// 0012B78C: return 0x1DE930 + index*4.
std::uint32_t table_1de930_entry_ptr(std::uint32_t index) {
    return 0x001DE930u + (index << 2);
}

// 0012B7B8: return *(u32*)(0x1DEE98 + index*4).
std::uint32_t table_1dee98_load(std::uint32_t index) {
    return ld32(0x001DEE98u + (index << 2));
}

} // namespace kd
