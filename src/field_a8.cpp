#include "field_a8.h"
#include "kd_mem.h"

namespace kd {

// 00151B84: object->[0xA8] = 0.
void obj_field_a8_clear(std::uint32_t obj) {
    st32(obj + 0xA8u, 0u);
}

// 00151BC0: object->[0xA8] = 1; returns 1.
std::uint32_t obj_field_a8_set_one(std::uint32_t obj) {
    st32(obj + 0xA8u, 1u);
    return 1u;
}

// 00151BCC: return object->[0xA8].
std::uint32_t obj_field_a8_get(std::uint32_t obj) {
    return ld32(obj + 0xA8u);
}

// 00151BD4: old = object->[0xA8]; object->[0xA8] = value; return old.
std::uint32_t obj_field_a8_set_get_old(std::uint32_t obj, std::uint32_t value) {
    std::uint32_t old = ld32(obj + 0xA8u);
    st32(obj + 0xA8u, value);
    return old;
}

} // namespace kd
