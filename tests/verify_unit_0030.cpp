// @units: 0030
// Oracle comparison tests for decompiled unit_0030 functions:
// list24 helpers, 001C0FF0 global load, and 001C1338 thunk.
#include "ps2_verify.hpp"
#include "kd_mem.h"
#include "list24.h"
#include "alloc_wrappers.h"

#include <cstdlib>

namespace gen {
void unit_0031(ps2::Cpu &c, std::uint32_t entry, std::uint32_t) {
    // 001C7ED8 is unit_0031 case 356; 001C1338 tail-calls it with
    // r4 = *(0x001ED9A4), r5 = pointer argument.
    if (entry == 356u) {
        kdverify::trace.push_back("CALL_001C7ED8:" + kdverify::hex32(c.r[4].w[0]) + ":" +
                                  kdverify::hex32(c.r[5].w[0]));
        c.pc = c.r[31].w[0];
        return;
    }
    kdverify::unexpected_unit("0031", entry);
}
} // namespace gen

using namespace kdverify;

int main() {
    int checks = 0, failures = 0;
    auto run = [&](const char *name, const char *unit, ps2::UnitFn fn, std::uint32_t addr,
                   std::array<std::uint32_t, 4> args, auto setup, auto decomp, bool check_ret,
                   std::initializer_list<std::pair<std::uint32_t, std::uint32_t>> ranges) {
        ++checks;
        if (!check_case(name, unit, fn, addr, args, setup, decomp, check_ret, ranges)) ++failures;
    };

    // 001C0A58: insert key-only node at list head.
    run("001c0a58 insert key-only", "0030", gen::unit_0030, 0x001C0A58u,
        std::array<std::uint32_t, 4>{0x11112222u, 0x00250000u, 0, 0},
        []() {
            w32(0x00207050u, 0x00300000u);
            for (int i = 0; i < 6; ++i) w32(0x00250000u + i * 4, 0xAAAAAAAAu);
            w32(0x001ED9A4u, 0x001ED6B8u);
        },
        [](std::uint32_t key, std::uint32_t node, std::uint32_t, std::uint32_t) {
            kd::list24_insert_key_only(key, node);
            return 0u;
        },
        false, {{0x00207050u, 4}, {0x00250000u, 24}});

    // 001C0AB0: insert node setting key and payload.
    run("001c0ab0 insert key+payload", "0030", gen::unit_0030, 0x001C0AB0u,
        std::array<std::uint32_t, 4>{0x01020304u, 0x00260000u, 0, 0},
        []() {
            w32(0x00207050u, 0x00300000u);
            for (int i = 0; i < 6; ++i) w32(0x00260000u + i * 4, 0xBBBBBBBBu);
        },
        [](std::uint32_t key, std::uint32_t node, std::uint32_t, std::uint32_t) {
            kd::list24_insert_key_payload(key, node);
            return 0u;
        },
        false, {{0x00207050u, 4}, {0x00260000u, 24}});

    auto setup_three = []() {
        const std::uint32_t A = 0x00230000u, B = 0x00230020u, C = 0x00230060u;
        w32(0x001ED9A4u, 0x001ED6B8u);
        w32(0x00207050u, A);
        w32(A + 0x00, 0); w32(A + 0x04, 0x0A0A0A0Au);
        w32(A + 0x08, 0x11u); w32(A + 0x0c, 0x0000DEADu);
        w32(A + 0x10, 0x1A1A1A1Au); w32(A + 0x14, B);
        w32(B + 0x00, 1); w32(B + 0x04, 0x0B0B0B0Bu);
        w32(B + 0x08, 0x22u); w32(B + 0x0c, 0x0000BEEFu);
        w32(B + 0x10, 0x1B1B1B1Bu); w32(B + 0x14, C);
        w32(C + 0x00, 0); w32(C + 0x04, 0x0C0C0C0Cu);
        w32(C + 0x08, 0x33u); w32(C + 0x0c, 0x0000CAFEu);
        w32(C + 0x10, 0x1C1C1C1Cu); w32(C + 0x14, 0);
    };

    // 001C0B08: unlink middle (flag=1 -> cleanup call), head, tail.
    run("001c0b08 unlink middle flag=1", "0030", gen::unit_0030, 0x001C0B08u,
        std::array<std::uint32_t, 4>{0x22u, 0, 0, 0},
        [&]() { setup_three(); },
        [](std::uint32_t key, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::list24_unlink_by_key(key);
        },
        true, {{0x00207050u, 4}, {0x00230000u, 0x60}});
    run("001c0b08 unlink head flag=0", "0030", gen::unit_0030, 0x001C0B08u,
        std::array<std::uint32_t, 4>{0x11u, 0, 0, 0},
        [&]() { setup_three(); w32(0x00230000u, 0); },
        [](std::uint32_t key, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::list24_unlink_by_key(key);
        },
        true, {{0x00207050u, 4}, {0x00230000u, 0x60}});
    run("001c0b08 unlink tail flag=0", "0030", gen::unit_0030, 0x001C0B08u,
        std::array<std::uint32_t, 4>{0x33u, 0, 0, 0},
        [&]() { setup_three(); w32(0x00230020u, 0); },
        [](std::uint32_t key, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::list24_unlink_by_key(key);
        },
        true, {{0x00207050u, 4}, {0x00230000u, 0x60}});

    // 001C0B80: remove node and unconditionally call 001C1338(node).
    run("001c0b80 remove head", "0030", gen::unit_0030, 0x001C0B80u,
        std::array<std::uint32_t, 4>{0x11u, 0, 0, 0},
        [&]() { setup_three(); w32(0x00230000u, 0); },
        [](std::uint32_t key, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::list24_remove_by_key(key);
            return 0u;
        },
        false, {{0x00207050u, 4}, {0x00230000u, 0x60}});
    run("001c0b80 remove middle flag=1", "0030", gen::unit_0030, 0x001C0B80u,
        std::array<std::uint32_t, 4>{0x22u, 0, 0, 0},
        [&]() { setup_three(); },
        [](std::uint32_t key, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::list24_remove_by_key(key);
            return 0u;
        },
        false, {{0x00207050u, 4}, {0x00230000u, 0x60}});

    // 001C0FF0: load global 0x001ED9A4.
    run("001c0ff0 load global 1ed9a4", "0030", gen::unit_0030, 0x001C0FF0u,
        std::array<std::uint32_t, 4>{0, 0, 0, 0},
        []() { w32(0x001ED9A4u, 0xCAFEBABEu); },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::load_global_1ed9a4();
        },
        true, {{0x001ED9A4u, 4}});

    // 001C1338: load handle from 0x001ED9A4 and tail-call 001C7ED8(handle, ptr).
    run("001c1338 thunk 1c7ed8", "0030", gen::unit_0030, 0x001C1338u,
        std::array<std::uint32_t, 4>{0x00270000u, 0, 0, 0},
        []() { w32(0x001ED9A4u, 0x001ED6B8u); },
        [](std::uint32_t ptr, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::thunk_001c7ed8(ptr);
            return 0u;
        },
        false, {});

    return finish(failures, checks);
}
