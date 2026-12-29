#include "vfs_helpers.h"
#include "kd_mem.h"

namespace kd {
namespace {
struct FrameGuard {
    std::uint32_t saved;
    explicit FrameGuard(std::uint32_t size) : saved(get_sp()) {
        set_sp(saved - size);
    }
    ~FrameGuard() { set_sp(saved); }
};

constexpr std::uint32_t kFlag1ff7fc = 0x001FF7FCu;
constexpr std::uint32_t kVfsObject1ff7d4 = 0x001FF7D4u;
constexpr std::uint32_t kGlobal1ffbc0 = 0x001FFBC0u;
constexpr std::uint32_t kNameBufA = 0x001E87A0u;
constexpr std::uint32_t kNameBufB = 0x001E89A0u;
constexpr std::uint32_t kSlashString = 0x001FF118u;
constexpr std::uint32_t kTweakTxt = 0x001FF7E0u;

constexpr std::uint32_t kStrChangeDir = 0x001F1B40u;
constexpr std::uint32_t kStrDeleteFile = 0x001F1B58u;
constexpr std::uint32_t kStrCreateSymlink = 0x001F1B70u;
constexpr std::uint32_t kStrMakeDir = 0x001FF808u;
constexpr std::uint32_t kStrCreateFile = 0x001FF818u;
constexpr std::uint32_t kStrCreateFileP1 = 0x001FF828u;
constexpr std::uint32_t kStrExecuteFile = 0x001FF838u;
constexpr std::uint32_t kStrSymlinkFmt = 0x001FF848u;
constexpr std::uint32_t kStrDeleteGroup = 0x001FF858u;
constexpr std::uint32_t kStrSomeGroup = 0x001FF868u;
constexpr std::uint32_t kStrGetTweakPtr = 0x001FF878u;
} // namespace

std::uint32_t vfs_flag_is_one() {
    return ld32(kFlag1ff7fc) == 1u ? 1u : 0u;
}

std::uint32_t vfs_set_flag_if_one(std::uint32_t value) {
    st32(kFlag1ff7fc, value == 1u ? 1u : 0u);
    return 1u;
}

void vfs_noop_00184ffc() {}
void vfs_noop_0018500c() {}

std::uint32_t vfs_copy_name_a(std::uint32_t src) {
    return call_001c3654(kNameBufA, src);
}

std::uint32_t vfs_copy_name_b(std::uint32_t src) {
    return call_001c3654(kNameBufB, src);
}

std::uint32_t vfs_copy_name_pair(std::uint32_t src_a, std::uint32_t src_b) {
    FrameGuard _fg(32u);
    (void)vfs_copy_name_a(src_a);
    return vfs_copy_name_b(src_b);
}

std::uint32_t vfs_change_directory(std::uint32_t path) {
    FrameGuard _fg(32u);
    (void)vfs_copy_name_pair(kStrChangeDir, path);
    return vfs_path_call_001862f4(ld32(kVfsObject1ff7d4), path);
}

std::uint32_t vfs_make_directory(std::uint32_t path) {
    FrameGuard _fg(32u);
    (void)vfs_copy_name_pair(kStrMakeDir, path);
    return vfs_tree_make_entry(ld32(kVfsObject1ff7d4), path);
}

void vfs_store_global_1ffbc0(std::uint32_t value) {
    st32(kGlobal1ffbc0, value);
}

std::uint32_t vfs_create_file(std::uint32_t path, std::uint32_t a2,
                              std::uint32_t a3) {
    FrameGuard _fg(64u);
    (void)vfs_copy_name_pair(kStrCreateFile, path);
    return vfs_tree_create_00185fc4(ld32(kVfsObject1ff7d4), path, a2, a3);
}

std::uint32_t vfs_create_file_p1_4arg(std::uint32_t path, std::uint32_t a2,
                                      std::uint32_t a3, std::uint32_t a4) {
    FrameGuard _fg(80u);
    (void)vfs_copy_name_pair(kStrCreateFileP1, path);
    return vfs_tree_create_0018605c(ld32(kVfsObject1ff7d4), path, a2, a3, a4);
}

std::uint32_t vfs_create_file_p1_5arg(std::uint32_t path, std::uint32_t a2,
                                      std::uint32_t a3, std::uint32_t a4,
                                      std::uint32_t a5) {
    FrameGuard _fg(96u);
    (void)vfs_copy_name_pair(kStrCreateFileP1, path);
    return vfs_tree_create_00186100(ld32(kVfsObject1ff7d4), path, a2, a3, a4,
                                    a5);
}

std::uint32_t vfs_execute_file(std::uint32_t path) {
    FrameGuard _fg(32u);
    (void)vfs_copy_name_pair(kStrExecuteFile, path);
    return vfs_tree_enter_path_00185f6c(ld32(kVfsObject1ff7d4), path);
}

std::uint32_t vfs_call_00186498(std::uint32_t path) {
    FrameGuard _fg(16u);
    const std::uint32_t obj = ld32(kVfsObject1ff7d4);
    return vfs_path_lookup_00186498(obj, path, ld32(obj));
}

std::uint32_t vfs_delete_file(std::uint32_t path) {
    FrameGuard _fg(32u);
    (void)vfs_copy_name_pair(kStrDeleteFile, path);
    (void)vfs_path_remove_node(ld32(kVfsObject1ff7d4), path);
    return 0u;
}

std::uint32_t vfs_delete_file_void(std::uint32_t path) {
    FrameGuard _fg(16u);
    (void)vfs_delete_file(path);
    return 0u;
}

std::uint32_t vfs_create_symlink(std::uint32_t src, std::uint32_t dst) {
    FrameGuard _fg(560u);
    const std::uint32_t buf = get_sp();
    (void)call_001c2fc0(buf, kStrSymlinkFmt, src, dst);
    (void)vfs_copy_name_pair(kStrCreateSymlink, buf);
    (void)vfs_tree_link_001861b0(ld32(kVfsObject1ff7d4), src, dst);
    return 0u;
}

std::uint32_t vfs_delete_group(std::uint32_t arg) {
    FrameGuard _fg(32u);
    (void)vfs_copy_name_pair(kStrDeleteGroup, kStrSomeGroup);
    (void)vfs_change_directory(kSlashString);
    const std::uint32_t obj = ld32(kVfsObject1ff7d4);
    return vfs_group_delete(ld32(obj + 4u), arg, obj);
}

std::uint32_t vfs_get_tweak_ptr(std::uint32_t arg) {
    FrameGuard _fg(32u);
    (void)vfs_copy_name_pair(kStrGetTweakPtr, arg);
    return vfs_tree_get_tweak_entry(ld32(kVfsObject1ff7d4), arg);
}

std::uint32_t vfs_dlist_unlink(std::uint32_t node,
                               std::uint32_t initial_r2) {
    std::uint32_t r2 = initial_r2;
    std::uint32_t next = ld32(node + 8u);
    std::uint32_t prev = ld32(node + 4u);
    if (next != 0u) {
        r2 = ld32(node + 4u);
        st32(next + 4u, r2);
        prev = ld32(node + 4u);
    }
    if (prev != 0u) {
        r2 = ld32(node + 8u);
        st32(prev + 8u, r2);
        st32(node + 4u, 0u);
    } else {
        st32(node + 4u, 0u);
    }
    st32(node + 8u, 0u);
    return r2;
}

void vfs_init_tweak_txt_buffer() {
    FrameGuard _fg(32u);
    const std::uint32_t ptr = call_0014c594(512u);
    st8(ptr, ld8(kSlashString));
    st8(ptr + 1u, ld8(kSlashString + 1u));
    (void)call_00182860(ptr, kTweakTxt);
    if (ptr != 0u) (void)call_0014c5c8(ptr);
}

std::uint32_t vfs_file_entry_create_00184488(
    std::uint32_t parent, std::uint32_t name, std::uint32_t a2,
    std::uint32_t a3, std::uint32_t f12, std::uint32_t f13,
    std::uint32_t f14) {
    FrameGuard _fg(192u);
    const std::uint32_t base = get_sp();
    (void)call_001c2fc0(base, 0x001FEF30u, parent, name);
    const std::uint32_t entry =
        call_0014cd30(ld32(0x001FFB64u), 44u, 8u);
    st32(entry + 28u, a2);
    st32(entry + 32u, f12);
    st32(entry + 36u, f13);
    st32(entry + 40u, f14);
    st32(entry + 12u, a3);
    st32(entry + 20u, 0x001F2E78u);
    st32(entry + 4u, 0u);
    st32(entry + 0u, 0u);
    st32(entry + 24u, 0u);
    st32(entry + 8u, 0u);
    return vfs_create_file(base, entry, 4u);
}

std::uint32_t vfs_file_entry_create_00184540(
    std::uint32_t parent, std::uint32_t name, std::uint32_t a2,
    std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
    std::uint32_t a6) {
    FrameGuard _fg(208u);
    const std::uint32_t base = get_sp();
    (void)call_001c2fc0(base, 0x001FEF30u, parent, name);
    const std::uint32_t entry =
        call_0014cd30(ld32(0x001FFB64u), 44u, 8u);
    st32(entry + 24u, 2u);
    st32(entry + 28u, a2);
    st32(entry + 32u, a3);
    st32(entry + 36u, a4);
    st32(entry + 40u, a5);
    st32(entry + 12u, a6);
    st32(entry + 20u, 0x001F5730u);
    st32(entry + 4u, 0u);
    st32(entry + 0u, 0u);
    st32(entry + 8u, 0u);
    return vfs_create_file(base, entry, 4u);
}

std::uint32_t vfs_file_entry_create_001845fc(
    std::uint32_t parent, std::uint32_t name, std::uint32_t a2,
    std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
    std::uint32_t a6) {
    FrameGuard _fg(208u);
    const std::uint32_t base = get_sp();
    (void)call_001c2fc0(base, 0x001FEF30u, parent, name);
    const std::uint32_t entry =
        call_0014cd30(ld32(0x001FFB64u), 44u, 8u);
    st32(entry + 24u, 1u);
    st32(entry + 28u, a2);
    st32(entry + 32u, a3);
    st32(entry + 36u, a4);
    st32(entry + 40u, a5);
    st32(entry + 12u, a6);
    st32(entry + 20u, 0x001F2DE8u);
    st32(entry + 4u, 0u);
    st32(entry + 0u, 0u);
    st32(entry + 8u, 0u);
    return vfs_create_file(base, entry, 4u);
}

std::uint32_t vfs_file_entry_create_001846b8(std::uint32_t parent,
                                             std::uint32_t name,
                                             std::uint32_t a2) {
    FrameGuard _fg(144u);
    const std::uint32_t base = get_sp();
    (void)call_001c2fc0(base, 0x001FEF30u, parent, name);
    const std::uint32_t entry =
        call_0014cd30(ld32(0x001FFB64u), 52u, 8u);
    (void)vfs_file_entry_init_0018471c(entry, a2);
    return vfs_create_file(base, entry, 4u);
}

std::uint32_t vfs_file_entry_init_0018471c(std::uint32_t entry,
                                           std::uint32_t a1) {
    st32(entry + 28u, entry + 48u);
    st32(entry + 24u, 2u);
    st32(entry + 8u, 1u);
    st32(entry + 20u, 0x001F56A0u);
    st32(entry + 44u, a1);
    st32(entry + 4u, 0u);
    st32(entry + 0u, 0u);
    st32(entry + 12u, 0u);
    return entry;
}

std::uint32_t vfs_entry_copy_name_00184758(std::uint32_t entry,
                                           std::uint32_t dst) {
    FrameGuard _fg(16u);
    return call_001c3654(dst, ld32(entry + 44u));
}

std::uint32_t vfs_entry_copy_name_0018477c(std::uint32_t entry,
                                           std::uint32_t dst) {
    FrameGuard _fg(16u);
    return call_001c3654(ld32(entry + 44u), dst);
}

namespace {
std::uint32_t vfs_entry_table_count(std::uint32_t array) {
    std::uint32_t count = 0u;
    if (ld32(array) != 0u) {
        std::uint32_t p = array;
        do {
            p += 4u;
            ++count;
        } while (ld32(p) != 0u);
    }
    return count;
}
} // namespace

std::uint32_t vfs_file_entry_create_00184798(std::uint32_t parent,
                                             std::uint32_t name,
                                             std::uint32_t a2,
                                             std::uint32_t array) {
    FrameGuard _fg(176u);
    const std::uint32_t base = get_sp();
    const std::uint32_t count = vfs_entry_table_count(array);
    (void)call_001c2fc0(base, 0x001FEF30u, parent, name);
    const std::uint32_t entry =
        call_0014cd30(ld32(0x001FFB64u), 48u, 8u);
    (void)vfs_file_entry_init_001848e4(entry, a2, array, count - 1u);
    return vfs_create_file(base, entry, 4u);
}

std::uint32_t vfs_file_entry_create_0018483c(std::uint32_t parent,
                                             std::uint32_t name,
                                             std::uint32_t a2,
                                             std::uint32_t array) {
    FrameGuard _fg(176u);
    const std::uint32_t base = get_sp();
    const std::uint32_t count = vfs_entry_table_count(array);
    (void)call_001c2fc0(base, 0x001FEF30u, parent, name);
    const std::uint32_t entry =
        call_0014cd30(ld32(0x001FFB64u), 48u, 8u);
    (void)vfs_file_entry_init_00184928(entry, a2, array, count - 1u);
    return vfs_create_file(base, entry, 4u);
}

std::uint32_t vfs_file_entry_init_001848e4(std::uint32_t entry,
                                           std::uint32_t a1,
                                           std::uint32_t array,
                                           std::uint32_t last_index) {
    st32(entry + 24u, 2u);
    st32(entry + 28u, a1);
    st32(entry + 36u, last_index);
    st32(entry + 12u, 1u);
    st32(entry + 20u, 0x001F56E8u);
    st32(entry + 44u, array);
    st32(entry + 4u, 0u);
    st32(entry + 0u, 0u);
    st32(entry + 32u, 0u);
    st32(entry + 40u, 1u);
    st32(entry + 8u, 0u);
    return entry;
}

std::uint32_t vfs_file_entry_init_00184928(std::uint32_t entry,
                                           std::uint32_t a1,
                                           std::uint32_t array,
                                           std::uint32_t) {
    st32(entry + 24u, 2u);
    st32(entry + 28u, a1);
    st32(entry + 8u, 1u);
    st32(entry + 20u, 0x001F56E8u);
    st32(entry + 44u, array);
    st32(entry + 4u, 0u);
    st32(entry + 0u, 0u);
    st32(entry + 12u, 0u);
    return entry;
}

std::uint32_t vfs_entry_copy_selected_00184960(std::uint32_t entry,
                                               std::uint32_t dst) {
    FrameGuard _fg(16u);
    const std::uint32_t index = ld32(ld32(entry + 28u));
    const std::uint32_t table = ld32(entry + 44u);
    return call_001c3654(dst, ld32(table + (index << 2)));
}

std::uint32_t vfs_entry_bind_name_00184998(std::uint32_t entry,
                                           std::uint32_t name) {
    FrameGuard _fg(64u);
    for (std::uint32_t i = 0u;; ++i) {
        if (ld32(entry + 36u) < i) return i << 2;
        const std::uint32_t table = ld32(entry + 44u);
        if (call_001c3510(name, ld32(table + (i << 2))) == 0u) {
            if (ld32(entry + 36u) < i) return 1u;
            const std::uint32_t out = ld32(entry + 28u);
            st32(out, i);
            return out;
        }
    }
}

std::uint32_t vfs_call_00184798(std::uint32_t a0, std::uint32_t a1,
                                std::uint32_t a2, std::uint32_t) {
    FrameGuard _fg(16u);
    static constexpr std::uint32_t kDescriptorTable = 0x001FF7C8u;
    return vfs_file_entry_create_00184798(a0, a1, a2, kDescriptorTable);
}

std::uint32_t vfs_init_pools() {
    FrameGuard _fg(16u);
    static constexpr std::uint32_t kPoolGlobals[5] = {
        0x001FFB50u, 0x001FFB54u, 0x001FFB58u, 0x001FFB5Cu, 0x001FFB60u};
    static constexpr std::uint32_t kElemSize[5] = {32u, 24u, 8u, 16u, 40u};
    static constexpr std::uint32_t kLimit1[5] = {10000u, 10000u, 3000u, 6000u,
                                                 3500u};
    static constexpr std::uint32_t kLimit2[5] = {100u, 100u, 0u, 0u, 0u};
    static constexpr std::uint32_t kArena1ffb64 = 0x001FFB64u;

    call_0014d2bc(ld32(kArena1ffb64));
    for (int i = 0; i < 5; ++i) {
        const std::uint32_t alloc = call_0014d210();
        const std::uint32_t pool = call_0014c934(
            alloc, kElemSize[i], kLimit1[i], kLimit2[i], 8u);
        st32(kPoolGlobals[i], pool);
    }
    return call_0014d2dc();
}

std::uint32_t vfs_init_core() {
    FrameGuard _fg(32u);
    static constexpr std::uint32_t kArena1fff34 = 0x001FFF34u;
    static constexpr std::uint32_t kArena1ffb64 = 0x001FFB64u;
    static constexpr std::uint32_t kNode1ff7d8 = 0x001FF7D8u;
    static constexpr std::uint32_t kObj1ff7d4 = 0x001FF7D4u;
    static constexpr std::uint32_t kGlobal1ffbc0 = 0x001FFBC0u;
    static constexpr std::uint32_t kConst1fff90 = 0x001FFF90u;
    static constexpr std::uint32_t kStrTable = 0x001F1480u;
    static constexpr std::uint32_t kVersionStr = 0x001F1B28u;
    static constexpr std::uint32_t kVtable = 0x001F57C0u;
    static constexpr std::uint32_t kDescriptorRange = 0x001FF7F0u;
    static constexpr std::uint32_t kDescriptorSize = 0x00124F80u;

    const std::uint32_t ctx = call_0014d210();
    const std::uint32_t node =
        call_0014cd30(ld32(kArena1fff34), kDescriptorSize, 8u);
    call_0014c754(node, kDescriptorSize, kDescriptorRange, 64u);
    st32(kArena1ffb64, node);
    call_0014d238(ctx);
    (void)vfs_init_pools();

    const std::uint32_t four = call_0014cd30(ld32(kArena1ffb64), 4u, 8u);
    st32(kGlobal1ffbc0, 0u);
    st32(kNode1ff7d8, four);
    st32(four, 0u);

    const std::uint32_t obj = call_0014cd30(ld32(kArena1ffb64), 312u, 8u);
    st32(obj + 308u, kVtable);
    st32(obj + 276u, 0x41800000u); // 16.0f
    st32(obj + 280u, 0x41000000u); // 8.0f
    st32(obj + 284u, 320u);
    st32(obj + 288u, 196u);
    st8(obj + 292u, 128u);
    st8(obj + 293u, 0u);
    st8(obj + 294u, 0u);
    st32(obj + 0u, 0u);
    st32(obj + 4u, 0u);
    st32(obj + 8u, 0u);
    st32(obj + 12u, 0u);

    for (std::uint32_t i = 0; i < 24u; ++i)
        st8(obj + 148u + i, ld8(kStrTable + i));

    for (std::uint32_t i = 0; i < 32u; ++i)
        st32(obj + 140u - i * 4u, 0u);

    st32(kObj1ff7d4, obj);

    st8(obj + 294u, 128u);
    st8(obj + 292u, 0u);
    st8(obj + 293u, 0u);
    st32(obj + 276u, 0x41800000u);
    st32(obj + 280u, 0x41000000u);
    st32(obj + 284u, 256u);
    const std::uint32_t scaled =
        (2u - ld32(kConst1fff90)) * 196u;
    st32(obj + 288u, scaled);
    st32(obj + 144u, 0u);

    (void)call_001c3654(obj + 148u, kVersionStr);
    (void)vfs_tree_set_root(obj, ld32(kNode1ff7d8));
    (void)vfs_tree_set_alternate(obj, ld32(kNode1ff7d8));
    return vfs_path_call_001862f4(obj, kSlashString);
}

std::uint32_t vfs_node_init(std::uint32_t node, std::uint32_t arg,
                            std::uint32_t extra) {
    FrameGuard _fg(48u);
    static constexpr std::uint32_t kGlobal1ffbc0 = 0x001FFBC0u;
    st32(node + 4u, 0u);
    st32(node + 8u, 0u);
    st32(node + 12u, 0u);
    st32(node + 20u, 0u);
    std::uint32_t ret = vfs_node_reset_pool(node, arg);
    const std::uint32_t group = ld32(kGlobal1ffbc0);
    st32(node + 16u, extra);
    st32(node + 0u, group);
    if (group != 0u) {
        ret = ld32(group + 8u) + 1u;
        st32(group + 8u, ret);
    }
    return ret;
}

std::uint32_t vfs_pool_alloc(std::uint32_t, std::uint32_t arg) {
    FrameGuard _fg(48u);
    static constexpr std::uint32_t kPool0 = 0x001FFB58u;
    static constexpr std::uint32_t kPool1 = 0x001FFB5Cu;
    static constexpr std::uint32_t kPool2 = 0x001FFB60u;
    const std::int32_t index =
        static_cast<std::int32_t>(call_001c3768(arg)) + 1;
    if (index < 9) {
        const std::uint32_t p = call_0014ca24(ld32(kPool0));
        (void)call_001c3a58(p, arg, 8u);
        return p;
    }
    if (index < 17) {
        const std::uint32_t p = call_0014ca24(ld32(kPool1));
        (void)call_001c3a58(p, arg, 16u);
        return p;
    }
    if (index < 41) {
        const std::uint32_t p = call_0014ca24(ld32(kPool2));
        (void)call_001c3a58(p, arg, 40u);
        return p;
    }
    return 0u;
}

std::uint32_t vfs_pool_free(std::uint32_t, std::uint32_t arg) {
    FrameGuard _fg(32u);
    static constexpr std::uint32_t kPool0 = 0x001FFB58u;
    static constexpr std::uint32_t kPool1 = 0x001FFB5Cu;
    static constexpr std::uint32_t kPool2 = 0x001FFB60u;
    const std::int32_t index =
        static_cast<std::int32_t>(call_001c3768(arg)) + 1;
    if (index < 9) return call_0014cb30(ld32(kPool0), arg);
    if (index < 17) return call_0014cb30(ld32(kPool1), arg);
    if (index < 41) return call_0014cb30(ld32(kPool2), arg);
    return 0u;
}

std::uint32_t vfs_node_reset_pool(std::uint32_t node, std::uint32_t arg) {
    FrameGuard _fg(48u);
    const std::uint32_t existing = ld32(node + 12u);
    if (existing != 0u) (void)vfs_pool_free(node, existing);
    const std::uint32_t p = vfs_pool_alloc(node, arg);
    st32(node + 12u, p);
    return p;
}

std::uint32_t vfs_format_paths(std::uint32_t a0, std::uint32_t a1) {
    FrameGuard _fg(1600u);
    static constexpr std::uint32_t kFmtString = 0x001FEBE8u; // "%s"
    static constexpr std::uint32_t kFmtSlash = 0x001FF7F8u;  // "%s/"
    const std::uint32_t sp = get_sp();
    st8(sp + 0u, ld8(kSlashString));
    st8(sp + 1u, ld8(kSlashString + 1u));
    (void)call_001c2fc0(sp + 1024u, kFmtString, a0);
    (void)call_001c2fc0(sp + 512u, kFmtSlash, a1);
    (void)call_001c3654(sp + 0u, sp + 512u);
    return call_00182754(sp + 0u, sp + 1024u);
}

std::uint32_t vfs_copy_component(std::uint32_t, std::uint32_t dst,
                                 std::uint32_t src) {
    for (;;) {
        st8(dst, ld8(src));
        const std::int8_t ch = static_cast<std::int8_t>(ld8(src));
        if (ch == 47) {
            st8(dst, 0u);
            return src + 1u;
        }
        dst += 1u;
        if (ch == 0) return 0u;
        src += 1u;
    }
}

std::uint32_t vfs_list_append_node(std::uint32_t head_slot,
                                   std::uint32_t node) {
    std::uint32_t cur = ld32(head_slot);
    if (cur == 0u) {
        st32(head_slot, node);
        return 0u;
    }
    for (;;) {
        const std::uint32_t next = ld32(cur + 4u);
        if (next == 0u) break;
        cur = next;
    }
    st32(cur + 4u, node);
    st32(node + 8u, cur);
    return 0u;
}

std::uint32_t vfs_list_find_by_name(std::uint32_t head_slot,
                                    std::uint32_t key) {
    std::uint32_t node = ld32(head_slot);
    while (node != 0u) {
        if (call_001c3510(ld32(node + 12u), key) == 0u) return node;
        node = ld32(node + 4u);
    }
    return 0u;
}

std::uint32_t vfs_list_find_meta(std::uint32_t head_slot, std::uint32_t index,
                                 std::uint32_t key) {
    std::uint32_t node = ld32(head_slot);
    const std::uint32_t off = index << 2;
    while (node != 0u) {
        const std::uint32_t meta = ld32(node + 16u);
        if (ld32(meta + off + 8u) == key) return node;
        node = ld32(node + 4u);
    }
    return 0u;
}

std::uint32_t vfs_list_contains(std::uint32_t head_slot,
                                std::uint32_t target) {
    std::uint32_t node = ld32(head_slot);
    while (node != 0u) {
        if (node == target) return 1u;
        node = ld32(node + 4u);
    }
    return 0u;
}

std::uint32_t vfs_node_init_keep(std::uint32_t node, std::uint32_t arg) {
    FrameGuard _fg(32u);
    (void)vfs_node_init(node, arg, 0u);
    return node;
}

std::uint32_t vfs_node_init_keep_extra(std::uint32_t node, std::uint32_t arg,
                                       std::uint32_t extra) {
    FrameGuard _fg(32u);
    (void)vfs_node_init(node, arg, extra);
    return node;
}

std::uint32_t vfs_tree_set_root(std::uint32_t obj, std::uint32_t node) {
    FrameGuard _fg(32u);
    st32(obj + 0u, node);
    if (ld32(obj + 4u) == 0u) st32(obj + 4u, node);
    std::uint32_t r2 = vfs_list_contains(ld32(obj), ld32(obj + 8u));
    if (r2 != 0u) return r2;
    r2 = ld32(obj);
    const std::uint32_t first = ld32(r2);
    st32(obj + 8u, first);
    return r2;
}

std::uint32_t vfs_tree_set_alternate(std::uint32_t obj, std::uint32_t node) {
    FrameGuard _fg(16u);
    const std::uint32_t old = ld32(obj);
    st32(obj + 4u, node);
    if (old == 0u) return vfs_tree_set_root(obj, node);
    return old;
}

std::uint32_t vfs_tree_enter_name(std::uint32_t obj, std::uint32_t name) {
    FrameGuard _fg(48u);
    std::uint32_t node = vfs_list_find_by_name(ld32(obj), name);
    if (node == 0u) {
        vfs_noop_0018500c();
        node = 0u;
    }
    const std::uint32_t meta =
        node != 0u ? ld32(node + 16u) : ld32(16u);
    return vfs_tree_set_root(obj, ld32(meta + 8u));
}

std::uint32_t vfs_path_walk_001863e0(std::uint32_t obj, std::uint32_t str,
                                     std::uint32_t flag) {
    FrameGuard _fg(592u);
    const std::uint32_t base = get_sp();
    if (static_cast<std::int8_t>(ld8(str)) == 47) {
        (void)vfs_tree_set_root(obj, ld32(obj + 4u));
        return vfs_path_walk_001863e0(obj, str + 1u, flag);
    }
    std::uint32_t cur = str;
    for (;;) {
        const std::uint32_t next =
            vfs_copy_component(obj, base, cur);
        if (call_001c3768(base) == 0u) return cur;
        if (next != 0u) {
            (void)vfs_tree_enter_name(obj, base);
            cur = next;
            continue;
        }
        if (flag == 0u) return cur;
        (void)vfs_tree_enter_name(obj, base);
        return cur;
    }
}

std::uint32_t vfs_path_call_001862f4(std::uint32_t obj, std::uint32_t path) {
    FrameGuard _fg(16u);
    return vfs_path_walk_001863e0(obj, path, 1u);
}

std::uint32_t vfs_path_lookup_00186498(std::uint32_t obj, std::uint32_t str,
                                       std::uint32_t field) {
    FrameGuard _fg(592u);
    const std::uint32_t base = get_sp();
    if (static_cast<std::int8_t>(ld8(str)) == 47) {
        return vfs_path_lookup_00186498(obj, str + 1u, ld32(obj + 4u));
    }
    std::uint32_t cur = str;
    for (;;) {
        const std::uint32_t next =
            vfs_copy_component(obj, base, cur);
        if (call_001c3768(base) == 0u) return 0u;
        const std::uint32_t node = vfs_list_find_by_name(field, base);
        if (node == 0u) return 0u;
        if (next == 0u) return 1u;
        const std::uint32_t meta = ld32(node + 16u);
        field = ld32(meta + 8u);
        cur = next;
    }
}


std::uint32_t vfs_path_remove_node(std::uint32_t obj, std::uint32_t path) {
    FrameGuard _fg(64u);
    const std::uint32_t original = ld32(obj);
    const std::uint32_t key =
        vfs_path_walk_001863e0(obj, path, 0u);
    const std::uint32_t node = vfs_list_find_by_name(ld32(obj), key);
    if (node == 0u) vfs_noop_0018500c();
    (void)vfs_list_remove_node(ld32(obj), node);
    return vfs_tree_set_root(obj, original);
}

std::uint32_t vfs_list_remove_node(std::uint32_t head_slot,
                                   std::uint32_t node) {
    FrameGuard _fg(32u);
    std::uint32_t r2 = ld32(head_slot);
    if (r2 == node) {
        r2 = ld32(node + 4u);
        st32(head_slot, r2);
    }
    r2 = vfs_dlist_unlink(node, r2);
    if (node != 0u) return vfs_node_destroy(node, 3u);
    return r2;
}

std::uint32_t vfs_list_clear_nodes(std::uint32_t head_slot,
                                   std::uint32_t initial_r2) {
    FrameGuard _fg(48u);
    std::uint32_t r2 = initial_r2;
    std::uint32_t node = ld32(head_slot);
    while (node != 0u) {
        const std::uint32_t next = ld32(node + 4u);
        r2 = vfs_list_remove_node(head_slot, node);
        node = next;
    }
    return r2;
}

std::uint32_t vfs_node_release(std::uint32_t node) {
    FrameGuard _fg(48u);
    const std::int32_t count =
        static_cast<std::int32_t>(ld32(node + 4u)) - 1;
    st32(node + 4u, static_cast<std::uint32_t>(count));
    if (count >= 0) return 0u;
    std::uint16_t tag = ld16(node);
    if (tag == 4u) {
        (void)call_0014cc5c(ld32(node + 8u));
        st32(node + 8u, 0u);
        tag = ld16(node);
    }
    if (tag != 3u) return 1u;
    if (ld16(node + 2u) != 0u) return 1u;
    const std::uint32_t child = ld32(node + 8u);
    if (child == 0u) {
        st32(node + 8u, 0u);
        return 1u;
    }
    if (ld32(child) != 0u) (void)vfs_list_clear_nodes(child);
    (void)call_00191660(child);
    st32(node + 8u, 0u);
    return 1u;
}

std::uint32_t vfs_node_destroy(std::uint32_t node, std::uint32_t flags) {
    FrameGuard _fg(48u);
    const std::uint32_t group = ld32(node);
    if (group != 0u) {
        st32(group + 8u, ld32(group + 8u) - 1u);
    }
    if (ld32(node + 12u) != 0u) {
        (void)vfs_pool_free(node, ld32(node + 12u));
        st32(node + 12u, 0u);
    }
    if (vfs_node_release(ld32(node + 16u)) != 0u) {
        (void)call_0014cb30(ld32(0x001FFB50u), ld32(node + 16u));
        st32(node + 16u, 0u);
    }
    std::uint32_t r2 = flags & 1u;
    if (r2 != 0u) {
        r2 = call_0014cb30(ld32(0x001FFB54u), node);
    }
    return r2;
}

std::uint32_t vfs_node_init_with_meta(std::uint32_t node, std::uint32_t arg,
                                      std::uint32_t a2, std::uint32_t a3,
                                      std::uint32_t a4, std::uint32_t a5,
                                      std::uint32_t flags) {
    FrameGuard _fg(144u);
    const std::uint32_t meta = call_0014ca24(ld32(0x001FFB50u));
    st16(meta, 0u);
    st32(meta + 24u, 0u);
    st32(meta + 28u, 0x001F57E0u);
    st16(meta + 2u, 0u);
    st32(meta + 4u, 0u);
    st32(meta + 20u, 0u);
    st32(meta + 16u, 0u);
    st32(meta + 12u, 0u);
    st32(meta + 8u, 0u);
    st32(meta + 8u, a2);
    st32(meta + 12u, a3);
    st32(meta + 16u, a4);
    st32(meta + 20u, a5);
    (void)call_00191650(meta, flags & 0xFFFFu);
    (void)vfs_node_init(node, arg, meta);
    return node;
}

std::uint32_t vfs_tree_add_entry(std::uint32_t head_slot,
                                 std::uint32_t name) {
    FrameGuard _fg(64u);
    const std::uint32_t four =
        call_0014cd30(ld32(0x001FFB64u), 4u, 8u);
    st32(four, 0u);
    const std::uint32_t node1 = call_0014ca24(ld32(0x001FFB54u));
    (void)vfs_node_init_with_meta(node1, name, four, 0u, 0u, 0u, 3u);
    (void)vfs_list_append_node(head_slot, node1);
    const std::uint32_t node2 = call_0014ca24(ld32(0x001FFB54u));
    (void)vfs_node_init_with_meta(node2, 0x001FF120u, head_slot, 0u, 0u, 0u,
                                  3u);
    const std::uint32_t meta2 = ld32(node2 + 16u);
    st16(meta2 + 2u, 1u);
    return vfs_list_append_node(four, node2);
}

std::uint32_t vfs_meta_descriptor(std::uint32_t node) {
    FrameGuard _fg(32u);
    const std::uint32_t meta = ld32(node + 16u);
    const std::uint32_t fn = ld32(meta + 8u);
    if (fn == 0u) return 0u;
    if (ld16(meta) == 1u) {
        (void)call_vfs_meta_fn(fn, ld32(meta + 12u), ld32(meta + 16u),
                               ld32(meta + 20u));
        const std::uint32_t meta2 = ld32(node + 16u);
        return ld16(meta2) == 3u ? ld32(meta2 + 8u) : 0u;
    }
    return ld16(meta) == 3u ? ld32(meta + 8u) : 0u;
}

std::uint32_t vfs_tree_enter_by_node(std::uint32_t obj,
                                     std::uint32_t node) {
    FrameGuard _fg(32u);
    const std::uint32_t target = vfs_meta_descriptor(node);
    if (target != 0u) return vfs_tree_set_root(obj, target);
    return target;
}

std::uint32_t vfs_tree_enter_process(std::uint32_t obj) {
    FrameGuard _fg(32u);
    const std::uint32_t node =
        vfs_list_find_by_name(ld32(obj), 0x001FF888u);
    if (node != 0u) return vfs_tree_enter_by_node(obj, node);
    return 0u;
}

std::uint32_t vfs_tree_make_entry(std::uint32_t obj, std::uint32_t path) {
    FrameGuard _fg(64u);
    const std::uint32_t original = ld32(obj);
    const std::uint32_t key =
        vfs_path_walk_001863e0(obj, path, 0u);
    const std::uint32_t node = vfs_list_find_by_name(ld32(obj), key);
    if (node == 0u) (void)vfs_tree_add_entry(ld32(obj), key);
    return vfs_tree_set_root(obj, original);
}

std::uint32_t vfs_tree_get_tweak_entry(std::uint32_t obj,
                                       std::uint32_t path) {
    FrameGuard _fg(64u);
    const std::uint32_t original = ld32(obj);
    const std::uint32_t key =
        vfs_path_walk_001863e0(obj, path, 0u);
    const std::uint32_t node = vfs_list_find_by_name(ld32(obj), key);
    if (node == 0u) return 0u;
    const std::uint32_t meta = ld32(node + 16u);
    std::uint32_t result = 0u;
    if (ld16(meta) == 4u) result = ld32(meta + 8u);
    (void)vfs_tree_set_root(obj, original);
    return result;
}

std::uint32_t vfs_tree_reset_00185730(std::uint32_t obj,
                                      std::uint32_t initial) {
    FrameGuard _fg(16u);
    if (ld32(obj + 12u) == 0u) return 0u;
    st32(obj + 12u, 0u);
    return vfs_tree_refresh(obj, 0x001FF118u, initial);
}

std::uint32_t vfs_group_delete(std::uint32_t list_slot, std::uint32_t group,
                               std::uint32_t initial_r2) {
    FrameGuard _fg(96u);
    std::uint32_t r2 = initial_r2;
    std::uint32_t node = ld32(list_slot);
    while (node != 0u) {
        const std::uint32_t meta = ld32(node + 16u);
        const std::uint32_t next = ld32(node + 4u);
        if (ld16(meta) == 3u) {
            std::uint32_t r4 = ld16(meta + 2u) != 0u ? 1u : 0u;
            if (ld32(node + 20u) != 0u) {
                const std::int32_t v =
                    static_cast<std::int32_t>(ld32(meta + 4u));
                if (v >= 1) r4 = 1u;
            }
            if (r4 == 0u) vfs_group_delete(ld32(meta + 8u), group, 0u);
        }
        r2 = ld32(node);
        if (r2 == group) {
            r2 = vfs_list_remove_node(list_slot, node);
        }
        node = next;
    }
    return r2;
}

std::uint32_t vfs_path_parent_meta(std::uint32_t obj) {
    FrameGuard _fg(32u);
    const std::uint32_t node =
        vfs_list_find_by_name(obj, 0x001FF120u);
    if (node == 0u) return 0u;
    const std::uint32_t meta = ld32(node + 16u);
    return vfs_list_find_meta(ld32(meta + 8u), 0u, obj);
}

namespace {
constexpr std::uint32_t kInputStatePtr1ff798 = 0x001FF798u;

std::uint32_t vfs_decay_00186548(std::uint32_t value) {
    const std::int32_t x = static_cast<std::int32_t>(value);
    const std::int32_t t = (x > -1) ? x : x + 3;
    const std::int32_t shifted = t >> 2;
    std::int32_t result = x - shifted;
    if (result < 3) result = 3;
    return static_cast<std::uint32_t>(result);
}
} // namespace

std::uint32_t vfs_format_status_00185e44(std::uint32_t obj,
                                          std::uint32_t desc,
                                          std::uint32_t dst,
                                          std::uint32_t out1,
                                          std::uint32_t out2,
                                          std::uint32_t out3) {
    FrameGuard _fg(64u);
    (void)obj;
    const std::uint32_t meta = ld32(desc + 16u);
    const std::uint16_t tag = ld16(meta);
    if (tag >= 5u) return 0u;
    switch (tag) {
    case 0u: {
        (void)call_001c2fc0(dst, 0x001FF8F8u, dst); // "----"
        st8(out1, 96u);
        st8(out2, 64u);
        st8(out3, 64u);
        return 64u;
    }
    case 1u: {
        const std::uint32_t ret = call_001c2fc0(dst, 0x001FF900u, dst); // "EXEC"
        st8(out1, 96u);
        st8(out2, 96u);
        st8(out3, 0u);
        return ret;
    }
    case 2u:
        (void)call_001c2fc0(dst, 0x001FF908u, dst); // "VIEW"
        st8(out1, 32u);
        st8(out2, 96u);
        st8(out3, 96u);
        return 96u;
    case 3u:
        (void)call_001c2fc0(dst, 0x001FF910u, dst); // " DIR"
        st8(out1, 32u);
        st8(out2, 96u);
        st8(out3, 32u);
        return 96u;
    case 4u:
        (void)call_001c2fc0(dst, 0x001FF918u, dst); // " TWK"
        st8(out1, 81u);
        st8(out2, 65u);
        st8(out3, 5u);
        return 5u;
    default:
        return 0u;
    }
}

std::uint32_t vfs_tree_enter_path_00185f6c(std::uint32_t obj,
                                           std::uint32_t path) {
    FrameGuard _fg(48u);
    const std::uint32_t original = ld32(obj);
    const std::uint32_t key = vfs_path_walk_001863e0(obj, path, 0u);
    const std::uint32_t node = vfs_list_find_by_name(ld32(obj), key);
    (void)vfs_tree_enter_by_node(obj, node);
    return vfs_tree_set_root(obj, original);
}

std::uint32_t vfs_tree_create_00185fc4(std::uint32_t obj, std::uint32_t path,
                                       std::uint32_t a2, std::uint32_t a3) {
    FrameGuard _fg(96u);
    const std::uint32_t original = ld32(obj);
    const std::uint32_t key = vfs_path_walk_001863e0(obj, path, 0u);
    const std::uint32_t node = call_0014ca24(ld32(0x001FFB54u));
    (void)vfs_node_init_with_meta(node, key, a2, 0u, 0u, 0u, a3);
    (void)vfs_list_append_node(ld32(obj), node);
    return vfs_tree_set_root(obj, original);
}

std::uint32_t vfs_tree_create_0018605c(std::uint32_t obj, std::uint32_t path,
                                       std::uint32_t a2, std::uint32_t a3,
                                       std::uint32_t a4) {
    FrameGuard _fg(112u);
    const std::uint32_t original = ld32(obj);
    const std::uint32_t key = vfs_path_walk_001863e0(obj, path, 0u);
    const std::uint32_t node = call_0014ca24(ld32(0x001FFB54u));
    (void)vfs_node_init_with_meta(node, key, a2, a3, 0u, 0u, a4);
    (void)vfs_list_append_node(ld32(obj), node);
    return vfs_tree_set_root(obj, original);
}

std::uint32_t vfs_tree_create_00186100(std::uint32_t obj, std::uint32_t path,
                                       std::uint32_t a2, std::uint32_t a3,
                                       std::uint32_t a4, std::uint32_t a5) {
    FrameGuard _fg(128u);
    const std::uint32_t original = ld32(obj);
    const std::uint32_t key = vfs_path_walk_001863e0(obj, path, 0u);
    const std::uint32_t node = call_0014ca24(ld32(0x001FFB54u));
    (void)vfs_node_init_with_meta(node, key, a2, a3, a4, 0u, a5);
    (void)vfs_list_append_node(ld32(obj), node);
    return vfs_tree_set_root(obj, original);
}

std::uint32_t vfs_tree_link_001861b0(std::uint32_t obj, std::uint32_t path_a,
                                     std::uint32_t path_b) {
    FrameGuard _fg(80u);
    const std::uint32_t original = ld32(obj);
    const std::uint32_t key = vfs_path_walk_001863e0(obj, path_b, 0u);
    std::uint32_t node = vfs_list_find_by_name(ld32(obj), key);
    if (node == 0u) vfs_noop_0018500c();
    (void)vfs_tree_set_root(obj, original);
    const std::uint32_t meta = ld32(node + 16u);
    const std::uint32_t count = ld32(meta + 4u) + 1u;
    st32(meta + 4u, count);
    const std::uint32_t alloc = call_0014ca24(ld32(0x001FFB54u));
    const std::uint32_t second = vfs_path_walk_001863e0(obj, path_a, 0u);
    const std::uint32_t created =
        vfs_node_init_keep_extra(alloc, second, meta);
    st32(created + 20u, 1u);
    return vfs_list_append_node(ld32(obj), created);
}

std::uint32_t vfs_init_demo_tree_00185800() {
    FrameGuard _fg(256u);
    const std::uint32_t arena = ld32(0x001FFB64u);
    const std::uint32_t obj = call_0014cd30(arena, 12u, 8u);
    st32(obj + 8u, 0u);
    st32(obj + 0u, 1u);
    st32(obj + 4u, 1u);
    st32(0x001FF894u, obj);
    vfs_store_global_1ffbc0(obj);

    (void)vfs_make_directory(0x001FF898u); // "/System"
    (void)vfs_make_directory(0x001FF8A0u); // "/System/Memory"
    (void)vfs_make_directory(0x001FF8B0u); // "/System/Video"
    (void)vfs_make_directory(0x001FF3C0u); // "/System/Sound"
    (void)vfs_make_directory(0x001F1B88u); // "/System/Performance"
    (void)vfs_create_file(0x001F1BA0u, 0x00144B08u, 1u);

    const std::uint32_t entry1 = call_0014cd30(arena, 44u, 8u);
    st32(entry1 + 28u, 0x001FEDC8u);
    st32(entry1 + 20u, 0x001F5730u);
    st32(entry1 + 4u, 0u);
    st32(entry1 + 0u, 0u);
    st32(entry1 + 24u, 2u);
    st32(entry1 + 32u, 1u);
    st32(entry1 + 36u, 16u);
    st32(entry1 + 40u, 1u);
    st32(entry1 + 8u, 0u);
    st32(entry1 + 12u, 1u);
    (void)vfs_create_file(0x001F1BC8u, entry1, 4u);

    const std::uint32_t entry2 = call_0014cd30(arena, 44u, 8u);
    st32(entry2 + 20u, 0x001F5730u);
    st32(entry2 + 28u, 0x001FEDCCu);
    st32(entry2 + 24u, 2u);
    st32(entry2 + 36u, 16u);
    st32(entry2 + 12u, 1u);
    st32(entry2 + 4u, 0u);
    st32(entry2 + 0u, 0u);
    st32(entry2 + 32u, 0u);
    st32(entry2 + 40u, 1u);
    st32(entry2 + 8u, 0u);
    (void)vfs_create_file(0x001F1BE8u, entry2, 4u);

    (void)vfs_make_directory(0x001FF8C0u); // "/Artist"
    (void)vfs_make_directory(0x001F1C08u); // "/Artist/Model_Viewer"
    (void)vfs_make_directory(0x001F1C20u); // "/Artist/Model_Viewer/Fog"
    (void)call_001418a4(0x001DFDA0u, 0x001F1C20u);
    (void)vfs_make_directory(0x001FF8C8u); // "/Projects"
    (void)vfs_make_directory(0x001F1C40u); // "/System/Resource"
    (void)vfs_make_directory(0x001F1C58u); // "/System/Resource/Fonts"

    const std::uint32_t buf = get_sp();
    const std::uint32_t name_table = 0x001DFB80u;
    std::uint32_t table_ptr = 0x001F14A0u;
    std::uint32_t str = ld32(name_table + (ld32(table_ptr) << 2));
    while (str != 0u) {
        (void)call_001c2fc0(buf, 0x001F1C70u, str);
        table_ptr += 4u;
        (void)vfs_make_directory(buf);
        str = ld32(name_table + (ld32(table_ptr) << 2));
    }

    (void)vfs_create_symlink(0x001FF8D8u, 0x001F1C40u);
    (void)vfs_create_symlink(0x001FF8E8u, 0x001F1C08u);
    vfs_store_global_1ffbc0(0u);
    return 0u;
}

std::uint32_t vfs_node_step_00185ca0(std::uint32_t obj) {
    FrameGuard _fg(32u);
    std::uint32_t r2 = ld32(obj + 8u);
    r2 = ld32(r2 + 4u);
    if (r2 == 0u) {
        r2 = ld32(obj + 8u);
    } else {
        const std::uint32_t r3 = ld32(r2);
        st32(obj + 8u, r2);
        if (r3 == 0u) {
            r2 = 1u;
        } else {
            r2 = ld32(r3 + 4u);
        }
        if (r2 != 0u) {
            r2 = ld32(ld32(obj + 8u));
            if (r2 != 0u) r2 = ld32(r2);
            else r2 = 1u;
            if (r2 != 0u) {
                r2 = ld32(obj + 8u);
            } else {
                (void)vfs_node_step_00185ca0(obj);
                r2 = ld32(obj + 8u);
            }
        } else {
            (void)vfs_node_step_00185ca0(obj);
            r2 = ld32(obj + 8u);
        }
    }
    const std::uint32_t r3 = r2;
    r2 = ld32(r2);
    if (r2 != 0u) r2 = ld32(r2 + 4u);
    else r2 = 1u;
    if (r2 != 0u) {
        r2 = ld32(r3);
        if (r2 != 0u) r2 = ld32(r2);
        else r2 = 1u;
        if (r2 != 0u) {
            st32(obj + 296u, 0u);
            return r2;
        }
    }
    r2 = vfs_node_step_00185d54(obj);
    st32(obj + 296u, 0u);
    return r2;
}

std::uint32_t vfs_node_step_00185d54(std::uint32_t obj) {
    FrameGuard _fg(32u);
    std::uint32_t r2 = ld32(obj + 8u);
    r2 = ld32(r2 + 8u);
    if (r2 == 0u) {
        st32(obj + 296u, 0u);
        return r2;
    }
    const std::uint32_t r3 = ld32(r2);
    st32(obj + 8u, r2);
    if (r3 == 0u) {
        r2 = 1u;
    } else {
        r2 = ld32(r3 + 4u);
    }
    if (r2 != 0u) {
        r2 = ld32(ld32(obj + 8u));
        if (r2 != 0u) r2 = ld32(r2);
        else r2 = 1u;
        if (r2 != 0u) {
            st32(obj + 296u, 0u);
            return r2;
        }
    }
    r2 = vfs_node_step_00185d54(obj);
    st32(obj + 296u, 0u);
    return r2;
}

std::uint32_t vfs_node_step_00185dc8(std::uint32_t obj) {
    FrameGuard _fg(16u);
    std::uint32_t r2 = ld32(obj + 8u);
    std::uint32_t r3 = ld32(r2 + 8u);
    const bool skip = (r3 == 0u);
    r3 = r2;
    if (!skip) {
        r2 = ld32(obj + 8u);
        for (;;) {
            r3 = ld32(r2 + 8u);
            st32(obj + 8u, r3);
            r2 = ld32(r3 + 8u);
            const bool cont = (r2 != 0u);
            r2 = ld32(obj + 8u);
            if (!cont) break;
        }
        r3 = r2;
    }
    r2 = ld32(r2);
    if (r2 != 0u) r2 = ld32(r2 + 4u);
    else r2 = 1u;
    if (r2 == 0u) {
        r2 = vfs_node_step_00185ca0(obj);
        return r2;
    }
    r2 = ld32(r3);
    if (r2 != 0u) r2 = ld32(r2);
    else r2 = 1u;
    if (r2 != 0u) return r2;
    r2 = vfs_node_step_00185ca0(obj);
    return r2;
}

std::uint32_t vfs_frame_update_00186548(std::uint32_t obj) {
    FrameGuard _fg(48u);
    if ((call_00183ae8(ld32(kInputStatePtr1ff798)) & 4096u) != 0u) {
        st32(obj + 300u, 0u);
        st32(obj + 304u, 15u);
        (void)vfs_node_step_00185d54(obj);
    }
    if ((call_00183ae8(ld32(kInputStatePtr1ff798)) & 16384u) != 0u) {
        st32(obj + 300u, 0u);
        st32(obj + 304u, 15u);
        (void)vfs_node_step_00185ca0(obj);
    }
    if ((call_00183ae8(ld32(kInputStatePtr1ff798)) & 4u) != 0u) {
        for (std::int32_t i = 14;;) {
            --i;
            (void)vfs_node_step_00185d54(obj);
            if (i < 0) break;
        }
    }
    if ((call_00183ae8(ld32(kInputStatePtr1ff798)) & 1u) != 0u) {
        for (std::int32_t i = 14;;) {
            --i;
            (void)vfs_node_step_00185ca0(obj);
            if (i < 0) break;
        }
    }
    if ((call_00183ae8(ld32(kInputStatePtr1ff798)) & 72u) != 0u) {
        (void)vfs_tree_enter_by_node(obj, ld32(obj + 8u));
    }
    if ((call_00183ae8(ld32(kInputStatePtr1ff798)) & 16u) != 0u) {
        (void)vfs_node_step_00185dc8(obj);
        const std::uint32_t node = ld32(obj + 8u);
        if (call_001c3510(0x001FF120u, ld32(node + 12u)) == 0u) {
            (void)vfs_tree_enter_by_node(obj, ld32(obj + 8u));
        }
    }
    if ((call_00183b14(ld32(kInputStatePtr1ff798)) & 4096u) != 0u) {
        const std::uint32_t value = ld32(obj + 300u) - 1u;
        st32(obj + 300u, value);
        if (static_cast<std::int32_t>(value) < -30) {
            const std::uint32_t decayed =
                vfs_decay_00186548(ld32(obj + 304u));
            st32(obj + 304u, decayed);
            st32(obj + 300u, decayed - 30u);
            (void)vfs_node_step_00185d54(obj);
        }
    }
    const std::uint32_t up_flags = call_00183b14(ld32(kInputStatePtr1ff798));
    if ((up_flags & 16384u) == 0u) return 0u;
    const std::uint32_t next = ld32(obj + 300u) + 1u;
    st32(obj + 300u, next);
    if (static_cast<std::int32_t>(next) < 31) return next;
    const std::uint32_t decayed = vfs_decay_00186548(ld32(obj + 304u));
    st32(obj + 304u, decayed);
    st32(obj + 300u, 30u - decayed);
    return vfs_node_step_00185ca0(obj);
}

std::uint32_t vfs_path_format_full(std::uint32_t obj, std::uint32_t out,
                                   std::uint32_t initial) {
    FrameGuard _fg(592u);
    const std::uint32_t base = get_sp();
    (void)call_001c2fc0(out, 0x001FEBC8u, initial);
    for (;;) {
        const std::uint32_t node = vfs_path_parent_meta(obj);
        if (node == 0u) break;
        (void)call_001c2fc0(base, 0x001FEF30u, ld32(node + 12u), out);
        (void)call_001c3654(out, base);
        const std::uint32_t parent =
            vfs_list_find_by_name(obj, 0x001FF120u);
        const std::uint32_t pmeta = ld32(parent + 16u);
        obj = ld32(pmeta + 8u);
    }
    (void)call_001c2fc0(base, 0x001FF920u, out);
    return call_001c3654(out, base);
}

std::uint32_t vfs_tree_refresh(std::uint32_t obj, std::uint32_t path,
                               std::uint32_t initial) {
    FrameGuard _fg(624u);
    (void)path;
    if (ld32(obj + 12u) == 0u) return 0u;
    const std::uint32_t old = ld32(obj + 12u);
    const std::uint32_t root = ld32(obj);
    st32(obj + 12u, 0u);
    if (root == 0u) return old;
    if (ld32(obj + 8u) == 0u) {
        st32(obj + 8u, ld32(root));
    }
    const std::uint32_t base = get_sp() + 512u;
    (void)vfs_path_format_full(ld32(obj), get_sp(), initial);
    const std::uint32_t field = ld32(obj + 8u);
    std::uint32_t cur = field != 0u ? field : ld32(ld32(obj));
    std::uint32_t r2 = ld32(cur + 8u);
    std::uint32_t steps = 0u;
    while (r2 != 0u) {
        cur = r2;
        ++steps;
        if (steps < 15u) {
            r2 = ld32(cur + 8u);
        } else {
            r2 = 0u;
        }
    }
    if (cur == 0u) return 0u;
    std::uint32_t meta = ld32(cur + 16u);
    std::uint32_t visited = 0u;
    for (;;) {
        if (ld16(meta) == 4u) {
            const std::uint32_t target = ld32(meta + 8u);
            const std::uint32_t desc = ld32(target + 20u);
            const std::int16_t off =
                static_cast<std::int16_t>(ld16(desc + 8u));
            const std::uint32_t fn = ld32(desc + 12u);
            (void)call_vfs_node_callback(
                fn, target + static_cast<std::uint32_t>(
                                 static_cast<std::int32_t>(off)),
                base, target);
        }
        ++visited;
        if (visited >= 128u) return 0u;
        cur = ld32(cur + 4u);
        if (cur == 0u) return 1u;
        meta = ld32(cur + 16u);
    }
}


} // namespace kd
