#pragma once
#include <cstdint>

namespace kd {
// 0012F448: loads a level WAD path via 0014C594/001C2FC0/00182D9C/00182DF0/
// 0014C5C8.  Formats "WAD/level_%02d.wad" with the level argument and returns
// 1 on the 00182D9C success path, 0 otherwise.
std::uint32_t wad_load_level_file_helper(std::uint32_t level);

// 001302EC: prepares the level WAD path list (level/bikes/HUD) in the WAD
// manager object at 0x001FE814, opens/accumulates each WAD through
// 00182D9C/00182D4C/00182DF0, and updates the loading-progress globals.
std::uint32_t wad_load_level_wads();

// 00132EA4: checks the DB_WAD (0x001FE788) entry selected by the global
// lookup table behind 0x0020B370 through 0017EF54; when found, runs the
// 001326AC/0013288C setup pair, changes to "/Projects/Dynamo" (001EF938), and
// returns that change-directory result (0 when the entry is not found).
std::uint32_t wad_check_db_wad();
} // namespace kd
