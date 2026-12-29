#include "alloc_wrappers.h"
#include "kd_mem.h"

namespace kd {

// 001C1338: first arg becomes the global handle read from 0x001ED9A4; second
// arg is the original pointer; tail-call 001C7ED8.
void thunk_001c7ed8(std::uint32_t ptr) {
    call_001c7ed8(load_global_1ed9a4(), ptr);
}

} // namespace kd
