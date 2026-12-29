// Shared oracle-comparison harness for kinetica-decomp verification tests.
//
// Tests compile generated static-recomp units together with small ps2 runtime
// stubs and the decompiled C++ sources.  Each check runs the recompiled
// original and the C++ implementation from the same memory snapshot and
// compares return value, selected memory ranges, and boundary-call traces.
#pragma once

#include "ps2/generated.hpp"
#include "ps2/memory.hpp"
#include "units.hpp"
#include "generated_case_map.hpp"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace kdverify {

extern std::vector<std::string> trace;

std::string hex32(std::uint32_t v);
void clear_mem();
void load_elf_image();
void w32(std::uint32_t addr, std::uint32_t value);
std::uint32_t r32(std::uint32_t addr);

[[noreturn]] void unexpected_unit(const char *unit, std::uint32_t entry);

// Run one generated-unit entry with arguments a0..a3 and standard EE
// convention registers (gp set by entry, stack pointer, return sentinel).
// Memory is used as currently set up; callers snapshot/restore it.
std::uint32_t run_recomp_current(
    const char *unit, ps2::UnitFn fn, std::uint32_t addr,
    const std::array<std::uint32_t, 4> &args, std::uint32_t gp = 0x002039F0u,
    std::uint32_t sp = 0x00100000u, std::uint32_t ra = 0x00123450u,
    std::array<std::uint32_t, 3> extra = {0u, 0u, 0u},
    std::array<std::uint32_t, 3> fpu = {0u, 0u, 0u});

namespace detail {
template <typename DecompFn>
std::uint32_t invoke_decomp(DecompFn &fn, const std::array<std::uint32_t, 7> &a) {
    if constexpr (requires { fn(a[0], a[1], a[2], a[3], a[4], a[5], a[6]); }) {
        return fn(a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
    } else if constexpr (requires { fn(a[0], a[1], a[2], a[3], a[4], a[5]); }) {
        return fn(a[0], a[1], a[2], a[3], a[4], a[5]);
    } else if constexpr (requires { fn(a[0], a[1], a[2], a[3], a[4]); }) {
        return fn(a[0], a[1], a[2], a[3], a[4]);
    } else {
        return fn(a[0], a[1], a[2], a[3]);
    }
}
} // namespace detail

template <typename SetupFn, typename DecompFn>
bool check_case(const char *name, const char *unit, ps2::UnitFn fn, std::uint32_t addr,
                std::array<std::uint32_t, 4> args, SetupFn setup, DecompFn decomp,
                bool check_ret,
                std::initializer_list<std::pair<std::uint32_t, std::uint32_t>> ranges,
                std::uint32_t gp = 0x002039F0u,
                std::uint32_t sp = 0x00100000u,
                std::uint32_t ra = 0x00123450u,
                std::array<std::uint32_t, 3> extra = {0u, 0u, 0u},
                std::array<std::uint32_t, 3> fpu = {0u, 0u, 0u}) {
    clear_mem();
    setup();
    std::vector<std::uint8_t> initial(ps2::g_ram, ps2::g_ram + ps2::kRamSize);

    trace.clear();
    std::uint32_t oracle_ret = run_recomp_current(unit, fn, addr, args, gp, sp, ra, extra, fpu);
    std::vector<std::string> oracle_trace = trace;
    std::vector<std::uint8_t> oracle_mem(ps2::g_ram, ps2::g_ram + ps2::kRamSize);

    // Decompiled implementation on the same initial memory.
    std::memcpy(ps2::g_ram, initial.data(), ps2::kRamSize);
    trace.clear();
    const std::array<std::uint32_t, 7> all_args{args[0], args[1], args[2], args[3],
                                                 extra[0], extra[1], extra[2]};
    std::uint32_t decomp_ret = detail::invoke_decomp(decomp, all_args);
    const std::vector<std::string> &decomp_trace = trace;

    bool ok = true;
    if (oracle_trace != decomp_trace) {
        std::fprintf(stderr, "FAIL %s trace: recomp=[", name);
        for (const auto &s : oracle_trace) std::fprintf(stderr, "%s ", s.c_str());
        std::fprintf(stderr, "] decomp=[");
        for (const auto &s : decomp_trace) std::fprintf(stderr, "%s ", s.c_str());
        std::fprintf(stderr, "]\n");
        ok = false;
    }
    if (check_ret && oracle_ret != decomp_ret) {
        std::fprintf(stderr, "FAIL %s return: recomp=%08x decomp=%08x\n", name, oracle_ret,
                     decomp_ret);
        ok = false;
    }
    for (auto [a, n] : ranges) {
        if (std::memcmp(ps2::g_ram + a, oracle_mem.data() + a, n) != 0) {
            std::fprintf(stderr, "FAIL %s memory [%08x,+%u]:\n", name, a, n);
            for (std::uint32_t i = 0; i < n; i += 4) {
                std::uint32_t rv = ps2::load<std::uint32_t>(oracle_mem.data() + a + i);
                std::uint32_t dv = ps2::load<std::uint32_t>(ps2::g_ram + a + i);
                if (rv != dv) {
                    std::fprintf(stderr, "  +%02x recomp=%08x decomp=%08x\n", i, rv, dv);
                }
            }
            ok = false;
        }
    }
    if (ok) {
        std::printf("PASS %s\n", name);
    }
    return ok;
}

inline int finish(int failures, int checks) {
    std::printf("%d/%d checks passed\n", checks - failures, checks);
    return failures ? 1 : 0;
}

} // namespace kdverify
