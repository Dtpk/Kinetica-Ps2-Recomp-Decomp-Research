#include "stack_1e7268.h"
#include "kd_mem.h"

namespace kd {
namespace {
constexpr std::uint32_t kBasePtr = 0x001FEEF8u;
constexpr std::uint32_t kIndex = 0x001FEEFCu;
constexpr std::uint32_t kLimit = 0x001FEF00u;
} // namespace

// 0014C63C: limit=128; base=0x001E7268; index=128.
void stack_1e7268_init() {
    st32(kLimit, 128u);
    st32(kBasePtr, 0x001E7268u);
    st32(kIndex, 128u);
}

// 0014D210: if index == limit return 0; else return base[index].
std::uint32_t stack_1e7268_peek() {
    std::uint32_t idx = ld32(kIndex);
    std::uint32_t limit = ld32(kLimit);
    std::uint32_t base = ld32(kBasePtr);
    if (idx == limit) return 0u;
    return ld32(base + (idx << 2));
}

// 0014D2BC: idx = --index; base[idx] = value.
void stack_1e7268_push(std::uint32_t value) {
    std::uint32_t idx = ld32(kIndex) - 1u;
    std::uint32_t base = ld32(kBasePtr);
    st32(kIndex, idx);
    st32(base + (idx << 2), value);
}

// 0014D2DC: return base[index++].
std::uint32_t stack_1e7268_pop() {
    std::uint32_t idx = ld32(kIndex);
    std::uint32_t base = ld32(kBasePtr);
    std::uint32_t addr = base + (idx << 2);
    st32(kIndex, idx + 1u);
    return ld32(addr);
}

} // namespace kd
