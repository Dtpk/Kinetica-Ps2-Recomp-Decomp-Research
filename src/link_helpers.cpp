#include "link_helpers.h"
#include "kd_mem.h"

namespace kd {

void splice_node_14_to_0(std::uint32_t obj, std::uint32_t next) {
    std::uint32_t old = ld32(obj + 0x14u);
    st32(obj + 0x14u, next);
    st32(next, old);
}

} // namespace kd
