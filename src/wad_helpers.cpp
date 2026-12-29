#include "wad_helpers.h"
#include "kd_mem.h"
#include "vfs_helpers.h"

namespace kd {
namespace {
struct FrameGuard {
    std::uint32_t saved;
    explicit FrameGuard(std::uint32_t size) : saved(get_sp()) {
        set_sp(saved - size);
    }
    ~FrameGuard() { set_sp(saved); }
};

// Inserts an allocated/copied path string at the head of the WAD manager's
// doubly-linked list (sentinel at obj+104; node layout prev/next/string).
void wad_list_add_path(std::uint32_t obj, std::uint32_t path) {
    const std::uint32_t sentinel = obj + 104u;
    const std::uint32_t str_node = call_0014ca24(ld32(obj + 112u));
    (void)call_001c3654(str_node, path);
    const std::uint32_t node = call_0014ca24(ld32(0x001FEEB0u));
    const std::uint32_t old_head = ld32(sentinel + 4u);
    st32(sentinel + 4u, node);
    st32(node + 4u, old_head);
    st32(node + 0u, sentinel);
    st32(old_head + 0u, node);
    st32(node + 8u, str_node);
    st32(obj + 120u, 0u);
    st32(obj + 116u, 1u);
}

std::uint32_t wad_manager_callbacks_keyword() {
    const std::uint32_t base = ld32(0x0020B380u);
    const std::uint32_t table_base = ld32(base + 24u);
    const std::uint32_t row = ld32(base + 56u);
    const std::uint32_t index = ld32(base + 80u);
    const std::uint32_t table = ld32(table_base + (row << 4));
    return ld32(table + (index << 2));
}
} // namespace

std::uint32_t wad_load_level_file_helper(std::uint32_t level) {
    const std::uint32_t ptr = call_0014c594(8u);
    // Original prologue allocates 176 bytes; the formatted path is written at
    // the new frame pointer.
    FrameGuard _fg(176u);
    const std::uint32_t buf = get_sp();
    (void)call_001c2fc0(buf, 0x001F05D8u, level);
    const std::uint32_t opened = call_00182d9c(ptr, buf, 1u);
    if (opened == 0u) {
        (void)call_0014c5c8(ptr);
        return 0u;
    }
    (void)call_00182df0(ptr);
    (void)call_0014c5c8(ptr);
    return 1u;
}

std::uint32_t wad_load_level_wads() {
    FrameGuard _fg(288u);
    const std::uint32_t sp = get_sp();
    (void)call_00132d30();

    vfs_store_global_1ffbc0(ld32(0x001FE810u));
    st32(0x001FFC14u, 0u);

    const std::uint32_t level = ld32(0x001FE818u);
    st32(0x001FFECC, level);
    st32(0x001FE818u, 0xFFFFFFFFu);
    st32(0x001FF1B4u, 1u);
    (void)call_001c2fc0(sp, 0x001F0638u, level); // "WAD/level_%02d.WAD"

    const std::uint32_t obj = ld32(0x001FE814u);
    wad_list_add_path(obj, sp);
    wad_list_add_path(obj, 0x001FE160u); // "WAD/bikes.WAD"

    const uint32_t hud_mode = ld32(0x001FFE00u);
    uint32_t hud_path;
    if ((ld32(0x001FFD7Cu) ^ 2u) != 0u) {
        hud_path = 0x001FE190u; // "WAD/hud_1p.WAD"
    } else if (hud_mode == 2u || hud_mode == 4u) {
        hud_path = 0x001FE170u; // "WAD/hud_2ph.WAD"
    } else {
        hud_path = 0x001FE180u; // "WAD/hud_2pv.WAD"
    }
    wad_list_add_path(obj, hud_path);

    const bool swapped = ld32(0x001FFE08u) != 0u;
    uint32_t loading_index = 0u;
    if (swapped) {
        const std::int32_t value = static_cast<std::int32_t>(ld32(0x001FE81Cu));
        loading_index = static_cast<std::uint32_t>(value % 11) + 1u;
    }

    const std::uint32_t callback = wad_manager_callbacks_keyword();
    if (callback != 0u) (void)call_00164760(callback);

    const std::uint32_t loading_ret = call_0010b2a8(0x001FE0F0u); // "Loading"

    st32(0x001FCD8Cu, swapped ? loading_index : 0u);
    st32(0x001FFE04u, 2u);
    st32(obj + 132u, loading_ret);
    st32(obj + 136u, 0u);

    const std::uint32_t sentinel = obj + 104u;
    const std::uint32_t handle = sp + (swapped ? 144u : 128u);
    std::uint32_t node = ld32(obj + 104u);
    while (node != sentinel) {
        const std::uint32_t path = ld32(node + 8u);
        (void)call_00182d9c(handle, path, 1u);
        const std::uint32_t size = call_00182d4c(handle);
        st32(obj + 136u, ld32(obj + 136u) + size);
        (void)call_00182df0(handle);
        node = ld32(node);
    }

    if (swapped) {
        const std::uint32_t next = ld32(0x001FE81Cu) + 1u;
        st32(obj + 140u, ld32(obj + 136u));
        st32(0x001FE81Cu, next);
        return next;
    }
    const std::uint32_t total = ld32(obj + 136u);
    st32(obj + 140u, total);
    return total;
}

std::uint32_t wad_check_db_wad() {
    FrameGuard _fg(16u);
    (void)call_00168390(ld32(0x0020B370u));
    const std::uint32_t table = ld32(0x002039F0u - 17408u);
    const std::uint32_t index = ld32(0x002039F0u - 17404u);
    const std::uint32_t found =
        call_0017ef54(ld32(table + (index << 2u)), 0x001FE788u); // "DB_WAD"
    if (found == 0u) return 0u;
    (void)call_001326ac();
    (void)call_0013288c();
    return vfs_change_directory(0x001EF938u); // "/Projects/Dynamo"
}

} // namespace kd
