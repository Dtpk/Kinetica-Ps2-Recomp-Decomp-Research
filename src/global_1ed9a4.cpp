#include "kd_mem.h"
#include "list24.h"

namespace kd {

// Reads the 32-bit global at 0x001ED9A4 (ps2 address). Evidence: 001C0FF0.
std::uint32_t load_global_1ed9a4() {
    return ld32(0x001ED9A4u);
}

} // namespace kd
