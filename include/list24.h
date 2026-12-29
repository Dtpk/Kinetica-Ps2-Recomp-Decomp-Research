#pragma once
#include <cstdint>

namespace kd {
// Node layout evidenced from 001C0A58/001C0AB0/001C0B08:
//   +0x00 flag (non-zero -> call 001C1338(node+0x0c) on removal)
//   +0x04 zeroed padding
//   +0x08 key searched by list24_unlink_by_key
//   +0x0c payload value/pointer
//   +0x10 zeroed padding
//   +0x14 next pointer (global head at 0x00207050)
constexpr std::uint32_t kListHead = 0x00207050u;

void list24_insert_key_only(std::uint32_t key, std::uint32_t node);
void list24_insert_key_payload(std::uint32_t key, std::uint32_t node);
std::uint32_t list24_unlink_by_key(std::uint32_t key);
void list24_remove_by_key(std::uint32_t key);

}
