// @units: 0000 0011 0030 0032
// Oracle checks for boot/entry wrappers and init path (00100008, 001000E0,
// 001000E8, 001000F0, 00100130, 00147080, 0014710C, 00147114).
#include "ps2_verify.hpp"
#include "boot_wrappers.h"
#include "alloc_wrappers.h"
#include "kd_mem.h"
#include "stack_1e7268.h"

namespace gen {
void unit_0031(ps2::Cpu &c, std::uint32_t entry, std::uint32_t) {
    if (entry == 356u) { // 001C7ED8
        kdverify::trace.push_back("CALL_001C7ED8:" + kdverify::hex32(c.r[4].w[0]) + ":" +
                                  kdverify::hex32(c.r[5].w[0]));
        c.pc = c.r[31].w[0];
        return;
    }
    kdverify::unexpected_unit("0031", entry);
}

// The boot targets invoke a small set of unit_0013 helpers.  The stack helpers
// are already verified and run their decompiled bodies; 0014C754 is treated as
// an opaque boundary with a matched trace.  Cases 33/50 are only reached from
// the generated 00146E90 body during the 00147114 dispatch and return 0.
void unit_0013(ps2::Cpu &c, std::uint32_t entry, std::uint32_t) {
    switch (entry) {
    case 25u: // 0014C63C stack_1e7268_init
        kd::stack_1e7268_init();
        break;
    case 26u: // 0014C754
        kd::call_0014c754(c.r[4].w[0], c.r[5].w[0], c.r[6].w[0], c.r[7].w[0]);
        break;
    case 33u: // 0014C934 (used by 00146E90)
        c.r[2].w[0] = 0u;
        break;
    case 50u: // 0014CD30 (used by 00146E90)
        c.r[2].w[0] = 0u;
        break;
    case 67u: // 0014D210 stack_1e7268_peek
        c.r[2].w[0] = kd::stack_1e7268_peek();
        break;
    default:
        kdverify::unexpected_unit("0013", entry);
    }
    c.pc = c.r[31].w[0];
}

void unit_002F(ps2::Cpu &c, std::uint32_t entry, std::uint32_t) {
    if (entry == 98u) { // 001BCFF0
        kd::call_001bcff0(c.r[4].w[0], c.r[5].w[0]);
        c.pc = c.r[31].w[0];
        return;
    }
    kdverify::unexpected_unit("002F", entry);
}

void unit_0020(ps2::Cpu &c, std::uint32_t entry, std::uint32_t) {
    switch (entry) {
    case 345u: // 00182B5C
        kd::call_00182b5c(c.r[4].w[0], c.r[5].w[0], c.r[6].w[0]);
        break;
    case 431u: // 001838B8
        kd::call_001838b8();
        break;
    case 272u: // 001824F4
        kd::call_001824f4();
        break;
    case 291u: // 001825BC
        kd::call_001825bc();
        break;
    case 287u: // 00182590
        kd::call_00182590();
        break;
    default:
        kdverify::unexpected_unit("0020", entry);
    }
    c.pc = c.r[31].w[0];
}
} // namespace gen

namespace kd {
// 00146E90 is an internal call in the generated 00147114 path.  It is left as
// an opaque boundary here; writing its fixed stack-reserve global verifies
// that init_main_args reaches the call without duplicating its full body.
void call_00146e90() {
    st32(0x001FEEC4u, 8192u);
}
} // namespace kd

using namespace kdverify;

int main() {
    int checks = 0, failures = 0;
    auto run = [&](const char *name, const char *unit, ps2::UnitFn fn, std::uint32_t addr,
                   std::array<std::uint32_t, 4> args, auto setup, auto decomp, bool check_ret,
                   std::initializer_list<std::pair<std::uint32_t, std::uint32_t>> ranges,
                   std::uint32_t gp = 0x002039F0u, std::uint32_t sp = 0x00100000u) {
        kd::set_sp(sp);
        ++checks;
        if (!check_case(name, unit, fn, addr, args, setup, decomp, check_ret, ranges, gp, sp))
            ++failures;
    };

    // 001000F0: initializes node 0x002001C8 with key/payload 0x001D7A88 and
    // links it at the head of list 0x00207050.
    run("001000f0 init node 1d7a88", "0000", gen::unit_0000, 0x001000F0u, {0, 0, 0, 0},
        []() {
            w32(0x00207050u, 0x00300000u);
            for (int i = 0; i < 6; ++i) w32(0x002001C8u + i * 4, 0xAAAAAAAAu);
        },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::init_list_node_1d7a88();
            return 0u;
        },
        false, {{0x00207050u, 4}, {0x002001C8u, 24}});

    // 00100130: removes key 0x001D7A88 from list 0x00207050 (cleanup flag 0).
    run("00100130 remove key 1d7a88 flag=0", "0000", gen::unit_0000, 0x00100130u,
        {0, 0, 0, 0},
        []() {
            w32(0x001ED9A4u, 0x001ED6B8u);
            w32(0x00207050u, 0x00280000u);
            w32(0x00280000u + 0x00u, 0u);
            w32(0x00280000u + 0x08u, 0x001D7A88u);
            w32(0x00280000u + 0x0Cu, 0x00290000u);
            w32(0x00280000u + 0x14u, 0x00281000u);
        },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::remove_list_key_1d7a88();
            return 0u;
        },
        false, {{0x00207050u, 4}, {0x00280000u, 24}});

    // Same with cleanup flag=1: both should call 001C7ED8(handle, payload).
    run("00100130 remove key 1d7a88 flag=1", "0000", gen::unit_0000, 0x00100130u,
        {0, 0, 0, 0},
        []() {
            w32(0x001ED9A4u, 0x001ED6B8u);
            w32(0x00207050u, 0x00280000u);
            w32(0x00280000u + 0x00u, 1u);
            w32(0x00280000u + 0x08u, 0x001D7A88u);
            w32(0x00280000u + 0x0Cu, 0x00290000u);
            w32(0x00280000u + 0x14u, 0u);
        },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::remove_list_key_1d7a88();
            return 0u;
        },
        false, {{0x00207050u, 4}, {0x00280000u, 24}});

    // 001000E0: Exit(0) wrapper.
    run("001000e0 exit wrapper", "0000", gen::unit_0000, 0x001000E0u, {0, 0, 0, 0},
        []() { w32(0x001FFB80u, 0x11223344u); },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::exit_001000e0();
            return 0u;
        },
        true, {{0x001FFB80u, 4}});

    // 001000E8: ExitThread(status) wrapper; status is whatever r4 holds.
    run("001000e8 exit thread wrapper", "0000", gen::unit_0000, 0x001000E8u,
        {0xCAFEBABEu, 0, 0, 0},
        []() { w32(0x001FFB80u, 0x55667788u); },
        [](std::uint32_t status, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::exit_thread_001000e8(status);
            return 0u;
        },
        true, {{0x001FFB80u, 4}});

    // 0014710C: gp-relative store to 0x001FFCB0 (gp=0x002039F0).
    run("0014710c store global 1ffcb0", "0011", gen::unit_0011, 0x0014710Cu,
        {0x12345678u, 0, 0, 0},
        []() { w32(0x001FFCB0u, 0xAAAAAAAAu); },
        [](std::uint32_t value, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::store_global_1ffcb0(value);
            return 0u;
        },
        false, {{0x001FFCB0u, 4}});

    // 00147080: initializes stack globals, stores heap bounds at
    // 0x001FFB7C/0x001FFB78, invokes 0014C754, peeks stack, and writes
    // 0x001FFF34/0x001C1338/0x001C1310.
    run("00147080 init heap", "0011", gen::unit_0011, 0x00147080u, {0, 0, 0, 0},
        []() {
            w32(0x001FFB7Cu, 0x11111111u);
            w32(0x001FFB78u, 0x22222222u);
            w32(0x001FFF34u, 0x33333333u);
            w32(0x001C1338u, 0x44444444u);
            w32(0x001C1310u, 0x55555555u);
            for (std::uint32_t a = 0x001FEEF8u; a < 0x001FEF04u; a += 4) {
                w32(a, 0x66666666u);
            }
        },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::init_heap_like();
        },
        true,
        {{0x001FFB7Cu, 4}, {0x001FFB78u, 4}, {0x001FFF34u, 4},
         {0x001C1338u, 4}, {0x001C1310u, 4}, {0x001FEEF8u, 12}});

    // 00147114: dispatches the main init calls, saves incoming SP at
    // 0x001FFB80, switches to 0x01FFFFF0 around 00146E90..00182590, returns 0.
    run("00147114 init main args", "0011", gen::unit_0011, 0x00147114u,
        {0x00000003u, 0x00200084u, 0, 0},
        []() {
            w32(0x001FFCB0u, 0x00123456u);
            w32(0x001FFB80u, 0xAAAAAAAAu);
            w32(0x001FEEC4u, 0xBBBBBBBBu);
        },
        [](std::uint32_t argc, std::uint32_t argv, std::uint32_t, std::uint32_t) {
            return kd::init_main_args(argc, argv);
        },
        true, {{0x001FFB80u, 4}, {0x001FEEC4u, 4}}, 0x002039F0u, 0x00280030u);

    // 00100008: full entry sequence.  The BSS clear has an extra trailing
    // 16-byte store at 0x0020E150, so compare through 0x0020E160.
    run("00100008 entry", "0000", gen::unit_0000, 0x00100008u,
        {0x002036E0u, 0, 0, 0},
        []() {
            for (std::uint32_t a = 0x001FFC00u; a < 0x0020E160u; a += 4) {
                w32(a, 0xA5A50000u ^ (a * 0x00010001u));
            }
            w32(0x001D7A80u, 0xDEADBEEFu);
            w32(0x001FFB80u, 0x11111111u);
            w32(0x001FFB7Cu, 0x22222222u);
            w32(0x001FFB78u, 0x33333333u);
            w32(0x001FFF34u, 0x44444444u);
            w32(0x001C1338u, 0x55555555u);
            w32(0x001C1310u, 0x66666666u);
            w32(0x001FFCB0u, 0x77777777u);
            w32(0x001FEEC4u, 0x88888888u);
            for (std::uint32_t a = 0x001FEEF8u; a < 0x001FEF04u; a += 4) {
                w32(a, 0x99999999u);
            }
        },
        [](std::uint32_t boot_arg, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::entry_00100008(boot_arg);
        },
        true,
        {{0x001FFC00u, 0x0000E560u}, {0x001D7A80u, 4}, {0x001FFCB0u, 4},
         {0x001FFB80u, 4}, {0x001FFB7Cu, 4}, {0x001FFB78u, 4},
         {0x001FFF34u, 4}, {0x001C1338u, 4}, {0x001C1310u, 4},
         {0x001FEEF8u, 12}, {0x001FEEC4u, 4}});

    return finish(failures, checks);
}
