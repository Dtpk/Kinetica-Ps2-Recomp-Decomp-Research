#include "stack_1e7250.h"
#include "kd_mem.h"

namespace kd {
namespace {
constexpr std::uint32_t kBase = 0x001E7250u;
constexpr std::uint32_t kCount = 0x001FEBB0u;
} // namespace

// 0013FCCC: *count++; base[old_count] = value.
void stack_1e7250_push(std::uint32_t value) {
    std::uint32_t idx = ld32(kCount);
    st32(kBase + (idx << 2), value);
    st32(kCount, idx + 1u);
}

// 0013FCF0: idx = --*count; return base[idx].
std::uint32_t stack_1e7250_pop() {
    std::uint32_t idx = ld32(kCount) - 1u;
    st32(kCount, idx);
    return ld32(kBase + (idx << 2));
}

// 0013FD14: return *count != 0.
std::uint32_t stack_1e7250_nonempty() {
    return ld32(kCount) != 0u ? 1u : 0u;
}

// 0013FD20: values written at gp offsets -0x4e54..-0x4e40.
void reset_globals_1feb98_1febb0() {
    st32(0x001FEB9Cu, 0u);
    st32(0x001FEB98u, 1u);
    st32(0x001FEBA0u, 0u);
    st32(0x001FEBA4u, 0u);
    st32(0x001FEBA8u, 0u);
    st32(0x001FEBACu, 0u);
    st32(0x001FEBB0u, 0u);
}

} // namespace kd
