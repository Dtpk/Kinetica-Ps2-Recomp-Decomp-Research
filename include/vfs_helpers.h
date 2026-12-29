#pragma once
#include <cstdint>

namespace kd {
// Virtual File System wrapper helpers (unit_0021).

// 00184FC4: returns 1 iff *(u32*)0x001FF7FC == 1, else 0.
std::uint32_t vfs_flag_is_one();

// 00184FD4: stores (r4 == 1 ? 1 : 0) at 0x001FF7FC and returns 1.
std::uint32_t vfs_set_flag_if_one(std::uint32_t value);

// 00184FFC / 0018500C: no-op leaves.
void vfs_noop_00184ffc();
void vfs_noop_0018500c();

// 00185014: 001C3654(0x001E87A0, src), returns copy helper's r2.
std::uint32_t vfs_copy_name_a(std::uint32_t src);

// 00185038: 001C3654(0x001E89A0, src), returns copy helper's r2.
std::uint32_t vfs_copy_name_b(std::uint32_t src);

// 0018505C: copies src_a into name buffer A (0x001E87A0) and src_b into
// name buffer B (0x001E89A0), returning the second copy helper's result.
std::uint32_t vfs_copy_name_pair(std::uint32_t src_a, std::uint32_t src_b);

// String-tagged VFS wrappers.
std::uint32_t vfs_change_directory(std::uint32_t path);       // 00185088
std::uint32_t vfs_make_directory(std::uint32_t path);         // 001850C4
void vfs_store_global_1ffbc0(std::uint32_t value);            // 00185100
std::uint32_t vfs_create_file(std::uint32_t path, std::uint32_t a2,
                              std::uint32_t a3);              // 00185110
std::uint32_t vfs_create_file_p1_4arg(std::uint32_t path, std::uint32_t a2,
                                      std::uint32_t a3, std::uint32_t a4); // 0018516C
std::uint32_t vfs_create_file_p1_5arg(std::uint32_t path, std::uint32_t a2,
                                      std::uint32_t a3, std::uint32_t a4,
                                      std::uint32_t a5);      // 001851D8
std::uint32_t vfs_execute_file(std::uint32_t path);           // 00185254
std::uint32_t vfs_call_00186498(std::uint32_t path);          // 00185290
std::uint32_t vfs_delete_file(std::uint32_t path);            // 001852B8
std::uint32_t vfs_delete_file_void(std::uint32_t path);       // 001852F8
std::uint32_t vfs_create_symlink(std::uint32_t src,
                                 std::uint32_t dst);          // 00185318
std::uint32_t vfs_delete_group(std::uint32_t arg);            // 00185388
std::uint32_t vfs_get_tweak_ptr(std::uint32_t arg);           // 001853D8

// 00184D88: doubly-linked list unlink using node offsets +4/+8.
std::uint32_t vfs_dlist_unlink(std::uint32_t node,
                               std::uint32_t initial_r2 = 0u);

// 00184AFC: allocates 512 bytes, copies "/", calls 00182860(ptr,"Tweak.txt"),
// then 0014C5C8(ptr) when ptr != 0.
void vfs_init_tweak_txt_buffer();

// 00184488..00184998: file-entry builders and lookup helpers.  These format
// "%s/%s" into a stack buffer, allocate 44/48/52-byte entry descriptors from
// the arena at 0x001FFB64, initialize their tables/flags, and register the
// resulting file via 00185110.
std::uint32_t vfs_file_entry_create_00184488(
    std::uint32_t parent, std::uint32_t name, std::uint32_t a2,
    std::uint32_t a3, std::uint32_t f12, std::uint32_t f13,
    std::uint32_t f14);
std::uint32_t vfs_file_entry_create_00184540(
    std::uint32_t parent, std::uint32_t name, std::uint32_t a2,
    std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6);
std::uint32_t vfs_file_entry_create_001845fc(
    std::uint32_t parent, std::uint32_t name, std::uint32_t a2,
    std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6);
std::uint32_t vfs_file_entry_create_001846b8(std::uint32_t parent,
                                             std::uint32_t name,
                                             std::uint32_t a2);
std::uint32_t vfs_file_entry_init_0018471c(std::uint32_t entry,
                                           std::uint32_t a1);
std::uint32_t vfs_entry_copy_name_00184758(std::uint32_t entry,
                                           std::uint32_t dst);
std::uint32_t vfs_entry_copy_name_0018477c(std::uint32_t entry,
                                           std::uint32_t dst);
std::uint32_t vfs_file_entry_create_00184798(std::uint32_t parent,
                                             std::uint32_t name,
                                             std::uint32_t a2,
                                             std::uint32_t array);
std::uint32_t vfs_file_entry_create_0018483c(std::uint32_t parent,
                                             std::uint32_t name,
                                             std::uint32_t a2,
                                             std::uint32_t array);
std::uint32_t vfs_file_entry_init_001848e4(std::uint32_t entry,
                                           std::uint32_t a1,
                                           std::uint32_t array,
                                           std::uint32_t last_index);
std::uint32_t vfs_file_entry_init_00184928(std::uint32_t entry,
                                           std::uint32_t a1,
                                           std::uint32_t array,
                                           std::uint32_t last_index);
std::uint32_t vfs_entry_copy_selected_00184960(std::uint32_t entry,
                                               std::uint32_t dst);
std::uint32_t vfs_entry_bind_name_00184998(std::uint32_t entry,
                                           std::uint32_t name);

// 00184A14: tail-calls 00184798 with r7 = 0x001FF7C8 and forwards r4..r6.
std::uint32_t vfs_call_00184798(std::uint32_t a0, std::uint32_t a1,
                                std::uint32_t a2, std::uint32_t a3);

// 00184A34: initializes the five VFS node pools; returns 0014D2DC() result.
std::uint32_t vfs_init_pools();

// 00184B5C: initializes the 312-byte VFS object and descriptor globals.
std::uint32_t vfs_init_core();

// 00184D2C: initializes a VFS tree node and links it to the current group.
std::uint32_t vfs_node_init(std::uint32_t node, std::uint32_t arg,
                            std::uint32_t extra);

// 00184DBC: selects a pool by 001C3768(arg)+1 and reserves an entry.
std::uint32_t vfs_pool_alloc(std::uint32_t node, std::uint32_t arg);

// 00184E7C: selects a pool by 001C3768(arg)+1 and releases an entry.
std::uint32_t vfs_pool_free(std::uint32_t node, std::uint32_t arg);

// 00184EE4: releases the existing node+12 pool entry and reserves a new one.
std::uint32_t vfs_node_reset_pool(std::uint32_t node, std::uint32_t arg);

// 00184F34: formats two path buffers and calls 00182754.
std::uint32_t vfs_format_paths(std::uint32_t a0, std::uint32_t a1);

// 001863A0: copies src (r6) to dst (r5) up to NUL or '/'; on '/' writes NUL
// and returns src+1, otherwise returns 0.  r4 is unused.
std::uint32_t vfs_copy_component(std::uint32_t obj, std::uint32_t dst,
                                 std::uint32_t src);

// 0018674C: appends node to the list whose head slot is *head_slot using
// node+4 as next and node+8 as prev; returns 0.
std::uint32_t vfs_list_append_node(std::uint32_t head_slot,
                                   std::uint32_t node);

// 001868D8: walks list *head_slot via node+4 and returns the first node
// whose NUL-terminated name at ld32(node+12) equals key (001C3510), else 0.
std::uint32_t vfs_list_find_by_name(std::uint32_t head_slot,
                                    std::uint32_t key);

// 00186930: walks list *head_slot via node+4 and returns the first node
// where ld32(ld32(node+16) + (index<<2) + 8) == key, else 0.
std::uint32_t vfs_list_find_meta(std::uint32_t head_slot, std::uint32_t index,
                                 std::uint32_t key);

// 00186968: returns 1 iff target is in the list *head_slot (via node+4).
std::uint32_t vfs_list_contains(std::uint32_t head_slot,
                                std::uint32_t target);

// 00185A70 / 00185A9C: call 00184D2C(node, arg, 0/extra) and return node.
std::uint32_t vfs_node_init_keep(std::uint32_t node, std::uint32_t arg);
std::uint32_t vfs_node_init_keep_extra(std::uint32_t node, std::uint32_t arg,
                                       std::uint32_t extra);

// 00185C2C / 00185C54: maintain the 3-word object root/current/list fields.
std::uint32_t vfs_tree_set_alternate(std::uint32_t obj, std::uint32_t node);
std::uint32_t vfs_tree_set_root(std::uint32_t obj, std::uint32_t node);

// 00186348: looks up r5 under *(obj+0), then installs meta+8 via 00185C54.
std::uint32_t vfs_tree_enter_name(std::uint32_t obj, std::uint32_t name);

// 001863E0: processes slash-separated path components; returns pointer to
// the unprocessed component (or recursive result for a leading slash).
std::uint32_t vfs_path_walk_001863e0(std::uint32_t obj, std::uint32_t str,
                                     std::uint32_t flag);

// 001862F4: wrapper for 001863E0(obj, path, 1).
std::uint32_t vfs_path_call_001862f4(std::uint32_t obj, std::uint32_t path);

// 00186498: resolves each component against field list; returns 1 on success
// when all components resolve (with more segments following), else 0.
std::uint32_t vfs_path_lookup_00186498(std::uint32_t obj, std::uint32_t str,
                                       std::uint32_t field);

// 0018627C: walks path with flag 0, removes the found node from *obj, and
// restores the original root.
std::uint32_t vfs_path_remove_node(std::uint32_t obj, std::uint32_t path);

// 00186778 / 001867C8: detach/free one node or drain the list headed at *slot.
std::uint32_t vfs_list_remove_node(std::uint32_t head_slot,
                                   std::uint32_t node);
std::uint32_t vfs_list_clear_nodes(std::uint32_t head_slot,
                                   std::uint32_t initial_r2 = 0u);

// 001854D0: decrements node+4 and handles underflow metadata (tags 4/3).
std::uint32_t vfs_node_release(std::uint32_t node);

// 00185BA4: releases node resources according to flags (bit 0 frees node).
std::uint32_t vfs_node_destroy(std::uint32_t node, std::uint32_t flags);

// 00185AC4: allocates/initializes a 32-byte metadata node and initializes a
// VFS tree node with it; returns the first argument.
std::uint32_t vfs_node_init_with_meta(std::uint32_t node, std::uint32_t arg,
                                      std::uint32_t a2, std::uint32_t a3,
                                      std::uint32_t a4, std::uint32_t a5,
                                      std::uint32_t flags);

// 00186814: allocates a directory entry and ".." child entry.
std::uint32_t vfs_tree_add_entry(std::uint32_t head_slot,
                                 std::uint32_t name);

// 00186AA8 / 00186310: metadata callback/descriptor and name-based tree entry.
std::uint32_t vfs_meta_descriptor(std::uint32_t node);
std::uint32_t vfs_tree_enter_by_node(std::uint32_t obj, std::uint32_t node);

// 00185578: enters the tree entry named ".PROCESS" if present.
std::uint32_t vfs_tree_enter_process(std::uint32_t obj);

// 001855B8: walks path with flag 0, creates entry if missing, restores root.
std::uint32_t vfs_tree_make_entry(std::uint32_t obj, std::uint32_t path);

// 00185780: walks path with flag 0 and returns meta+8 for tag 4 entries.
std::uint32_t vfs_tree_get_tweak_entry(std::uint32_t obj, std::uint32_t path);

// 00185730: resets obj+12 and refreshes path "/" via 0018563C.
std::uint32_t vfs_tree_reset_00185730(std::uint32_t obj,
                                      std::uint32_t initial = 0u);

// 00185414: recursively removes nodes belonging to group pointer from list.
std::uint32_t vfs_group_delete(std::uint32_t list_slot, std::uint32_t group,
                               std::uint32_t initial_r2 = 0u);

// 0018563C: refreshes tree paths (calls 001869EC) and invokes tag-4 callbacks.
std::uint32_t vfs_tree_refresh(std::uint32_t obj, std::uint32_t path,
                               std::uint32_t initial);

// 00186998: looks up ".." and returns metadata key 0.
std::uint32_t vfs_path_parent_meta(std::uint32_t obj);

// 001869EC: builds full path from parent chain via %s/%s and "/%s".
std::uint32_t vfs_path_format_full(std::uint32_t obj, std::uint32_t out,
                                   std::uint32_t initial);

// 00185E44: looks up the metadata tag at ld16(ld32(r5+16)); for tags 0..4
// formats a status label via 001C2FC0 and writes three status bytes.
std::uint32_t vfs_format_status_00185e44(std::uint32_t obj,
                                          std::uint32_t desc,
                                          std::uint32_t dst,
                                          std::uint32_t out1,
                                          std::uint32_t out2,
                                          std::uint32_t out3);

// 00185F6C: walks path (flag 0), enters the found node via 00186310 and
// restores the original root.
std::uint32_t vfs_tree_enter_path_00185f6c(std::uint32_t obj,
                                           std::uint32_t path);

// 00185FC4 / 0018605C / 00186100: walk path, allocate a node, initialize it
// with metadata via 00185AC4, append to the current list and restore root.
std::uint32_t vfs_tree_create_00185fc4(std::uint32_t obj, std::uint32_t path,
                                       std::uint32_t a2, std::uint32_t a3);
std::uint32_t vfs_tree_create_0018605c(std::uint32_t obj, std::uint32_t path,
                                       std::uint32_t a2, std::uint32_t a3,
                                       std::uint32_t a4);
std::uint32_t vfs_tree_create_00186100(std::uint32_t obj, std::uint32_t path,
                                       std::uint32_t a2, std::uint32_t a3,
                                       std::uint32_t a4, std::uint32_t a5);

// 001861B0: walk path r6, find node, restore root, bump its metadata count,
// allocate a new node for path r5 sharing that metadata, set node+20=1 and
// append it to the current list.
std::uint32_t vfs_tree_link_001861b0(std::uint32_t obj, std::uint32_t path_a,
                                     std::uint32_t path_b);

// 00185CA0 / 00185D54 / 00185DC8: recursive node navigation helpers used by
// 00186548 to move the current node (obj+8) and clear obj+296 on failure.
std::uint32_t vfs_node_step_00185ca0(std::uint32_t obj);
std::uint32_t vfs_node_step_00185d54(std::uint32_t obj);
std::uint32_t vfs_node_step_00185dc8(std::uint32_t obj);

// 00185800: initializes the demo/global VFS object tree: allocates the root
// object, creates system/artist/resource directories, profile entries and
// symlinks, then clears the active VFS object global.
std::uint32_t vfs_init_demo_tree_00185800();

// 00186548: per-frame VFS object state update driven by input-status flags
// from 00183AE8/00183B14(*(0x001FF798)); updates obj+300/+304 and navigates
// the tree via 00185D54/00185CA0/00185DC8/00186310.
std::uint32_t vfs_frame_update_00186548(std::uint32_t obj);
} // namespace kd
