#include "list24.h"
#include "kd_mem.h"
#include "alloc_wrappers.h"

namespace kd {

void list24_insert_key_only(std::uint32_t key, std::uint32_t node) {
    std::uint32_t old_head = ld32(kListHead);
    st32(node + 0x08u, key);
    st32(node + 0x14u, old_head);
    st32(kListHead, node);
    st32(node + 0x04u, 0u);
    st32(node + 0x00u, 0u);
    st32(node + 0x0cu, 0u);
    st32(node + 0x10u, 0u);
}

void list24_insert_key_payload(std::uint32_t key, std::uint32_t node) {
    std::uint32_t old_head = ld32(kListHead);
    st32(node + 0x0cu, key);
    st32(node + 0x14u, old_head);
    st32(kListHead, node);
    st32(node + 0x08u, key);
    st32(node + 0x04u, 0u);
    st32(node + 0x00u, 0u);
    st32(node + 0x10u, 0u);
}

std::uint32_t list24_unlink_by_key(std::uint32_t key) {
    std::uint32_t link = kListHead; // address of head or predecessor's next field
    std::uint32_t node = ld32(link);
    if (node == 0u) {
        trap_001c0ef0();
    }
    for (;;) {
        std::uint32_t node_key = ld32(node + 0x08u);
        std::uint32_t next = ld32(node + 0x14u);
        if (node_key == key) {
            std::uint32_t payload = ld32(node + 0x0cu);
            std::uint32_t flag = ld32(node + 0x00u);
            st32(link, next);
            if (flag != 0u) {
                thunk_001c7ed8(payload);
            }
            return node;
        }
        if (next == 0u) {
            trap_001c0ef0();
        }
        link = node + 0x14u;
        node = next;
    }
}

void list24_remove_by_key(std::uint32_t key) {
    std::uint32_t node = list24_unlink_by_key(key);
    thunk_001c7ed8(node);
}

} // namespace kd
