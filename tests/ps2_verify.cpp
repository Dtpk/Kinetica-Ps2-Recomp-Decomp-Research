// Runtime stubs and common helpers for the isolated decomp verification tests.
#include "ps2_verify.hpp"

#include <fstream>
#include <iterator>

namespace ps2 {
alignas(4096) std::uint8_t g_ram[kRamSize + 64];
alignas(4096) std::uint8_t g_spr[kScratchpadSize];
std::uint32_t g_return_sentinel = 0;
bool g_watch_on = false;
std::uint32_t g_watch_base = 0, g_watch_end = 0;
void watch_hit(std::uint32_t, std::uint32_t, const char *) {}
void watch_span(std::uint32_t, std::uint32_t, const char *) {}
void init_watch() {}
void unmapped_report() {}

[[noreturn]] static void fail(const char *what, std::uint32_t a = 0) {
    std::fprintf(stderr, "stub hit: %s %08x\n", what, a);
    std::exit(3);
}
std::uint8_t slow_ld8(std::uint32_t a) { fail("slow_ld8", a); }
std::uint16_t slow_ld16(std::uint32_t a) { fail("slow_ld16", a); }
std::uint32_t slow_ld32(std::uint32_t a) { fail("slow_ld32", a); }
std::uint64_t slow_ld64(std::uint32_t a) { fail("slow_ld64", a); }
void slow_ld128(std::uint32_t a, Reg128 &) { fail("slow_ld128", a); }
void slow_st8(std::uint32_t a, std::uint8_t) { fail("slow_st8", a); }
void slow_st16(std::uint32_t a, std::uint16_t) { fail("slow_st16", a); }
void slow_st32(std::uint32_t a, std::uint32_t) { fail("slow_st32", a); }
void slow_st64(std::uint32_t a, std::uint64_t) { fail("slow_st64", a); }
void slow_st128(std::uint32_t a, const Reg128 &) { fail("slow_st128", a); }
void st8_other(std::uint32_t a, std::uint8_t v) { st8(a & (kRamSize - 1), v); }
void st16_other(std::uint32_t a, std::uint16_t v) { st16(a & (kRamSize - 1), v); }
void st32_other(std::uint32_t a, std::uint32_t v) { st32(a & (kRamSize - 1), v); }
void st64_other(std::uint32_t a, std::uint64_t v) { st64(a & (kRamSize - 1), v); }
void st128_other(std::uint32_t a, const Reg128 &v) { st128(a & (kRamSize - 1), v); }
void breakpoint(Cpu &, std::uint32_t a) { fail("breakpoint", a); }
__attribute__((weak)) void call(Cpu &, std::uint32_t a, std::uint32_t) { fail("call", a); }
bool preempt(Cpu &) { return false; }
} // namespace ps2

namespace kdverify {
__attribute__((weak)) void dispatch_hook(ps2::Cpu &c, const char *unit,
                                         std::uint32_t entry,
                                         std::uint32_t depth) {
    std::fprintf(stderr, "dispatch_hook: unit %s entry %u pc=%08x\n", unit,
                 entry, c.pc);
    std::exit(3);
}
} // namespace kdverify

namespace ps2 {
void dispatch(Cpu &c, std::uint32_t entry, std::uint32_t depth) {
    if (entry != 0u) {
        fail("dispatch_entry", entry);
    }
    for (const auto &e : kdverify::kCaseEntries) {
        if (e.addr == c.pc) {
            kdverify::dispatch_hook(c, e.unit, e.case_no, depth);
            return;
        }
    }
    fail("dispatch_pc", c.pc);
}
void bad_entry(Cpu &, std::uint32_t a) { fail("bad_entry", a); }
void syscall(Cpu &c, std::uint32_t a) {
    const std::uint32_t n = c.r[3].w[0];
    const std::uint32_t r4 = c.r[4].w[0];
    const std::uint32_t r5 = c.r[5].w[0];
    const std::uint32_t r6 = c.r[6].w[0];
    const std::uint32_t r7 = c.r[7].w[0];
    const std::uint32_t r8 = c.r[8].w[0];
    switch (n) {
    case 0x3Cu: { // SetupThread
        kdverify::trace.push_back(
            "SYS_3C:" + kdverify::hex32(r4) + ":" + kdverify::hex32(r5) + ":" +
            kdverify::hex32(r6) + ":" + kdverify::hex32(r7) + ":" +
            kdverify::hex32(r8));
        const std::uint32_t top = r5 == 0xFFFFFFFFu ? kRamSize - 0x1000u : r5 + r6;
        c.r[2].w[0] = top - 0x2A0u;
        return;
    }
    case 0x3Du: { // SetupHeap
        kdverify::trace.push_back("SYS_3D:" + kdverify::hex32(r4) + ":" +
                                  kdverify::hex32(r5));
        c.r[2].w[0] = r5 == 0xFFFFFFFFu ? c.r[29].w[0] : r4 + r5;
        return;
    }
    case 0x64u: // FlushCache
        kdverify::trace.push_back("SYS_64:" + kdverify::hex32(r4));
        c.r[2].w[0] = 0u;
        return;
    case 0x04u: // Exit
        kdverify::trace.push_back("SYS_04:" + kdverify::hex32(r4));
        c.r[2].w[0] = 0u;
        c.pc = g_return_sentinel;
        return;
    case 0x23u: // ExitThread
        kdverify::trace.push_back("SYS_23:" + kdverify::hex32(r4));
        c.r[2].w[0] = 0u;
        c.pc = g_return_sentinel;
        return;
    default:
        fail("syscall", n ? n : a);
    }
}
void probe(Cpu &, std::uint32_t a) { fail("probe", a); }
void stop(Cpu &, std::uint32_t a, const char *) { fail("stop", a); }
void trap(Cpu &, std::uint32_t a) { fail("trap", a); }
std::uint32_t mfc0(Cpu &, std::uint32_t, std::uint32_t) { return 0; }
void mtc0(Cpu &, std::uint32_t, std::uint32_t) {}
void set_interrupts(Cpu &, bool enabled) {
    kdverify::trace.push_back(enabled ? "INTS:1" : "INTS:0");
}
std::uint32_t eret(Cpu &) { return 0; }
bool cpcond0(Cpu &) { return false; }
std::uint32_t cfc1(Cpu &, std::uint32_t) { return 0; }
void ctc1(Cpu &, std::uint32_t, std::uint32_t) {}
std::uint32_t cfc2(Cpu &, std::uint32_t) { return 0; }
void ctc2(Cpu &, std::uint32_t, std::uint32_t) {}
void vcallms(Cpu &, std::uint32_t) {}
bool vu0_busy(Cpu &) { return false; }
void vu0_wait(Cpu &) {}
std::uint8_t *vu0_data() { static std::uint8_t d[16 * 32]{}; return d; }
} // namespace ps2

namespace kdverify {

std::vector<std::string> trace;

std::string hex32(std::uint32_t v) {
    char b[16];
    std::snprintf(b, sizeof b, "%08x", v);
    return b;
}

[[noreturn]] void unexpected_unit(const char *unit, std::uint32_t entry) {
    std::fprintf(stderr, "unexpected cross-unit call: unit %s entry %u (0x%x)\n", unit, entry,
                 entry);
    std::exit(3);
}

void clear_mem() {
    std::memset(ps2::g_ram, 0, ps2::kRamSize);
    std::memset(ps2::g_spr, 0, ps2::kScratchpadSize);
    trace.clear();
}

void load_elf_image() {
    static const char *path =
        "/workspace/kinetica/tools/ps2-native-recomp/games/kinetica/disc/SCUS_971.32";
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        std::fprintf(stderr, "cannot open ELF image %s\n", path);
        std::exit(3);
    }
    std::vector<unsigned char> d((std::istreambuf_iterator<char>(f)), {});
    // The single LOAD segment maps file offset 0x1000 at VA 0x00100000, size 0xFFBC4.
    std::memcpy(ps2::g_ram + 0x00100000u, d.data() + 0x1000u, 0xFFBC4u);
}

void w32(std::uint32_t addr, std::uint32_t value) {
    ps2::st32(addr, value);
}

std::uint32_t r32(std::uint32_t addr) {
    return ps2::ld32(addr);
}

std::uint32_t run_recomp_current(
    const char *unit, ps2::UnitFn fn, std::uint32_t addr,
    const std::array<std::uint32_t, 4> &args, std::uint32_t gp,
    std::uint32_t sp, std::uint32_t ra,
    std::array<std::uint32_t, 3> extra,
    std::array<std::uint32_t, 3> fpu) {
    std::uint32_t case_no = 0;
    if (!lookup_case(unit, addr, case_no)) {
        std::fprintf(stderr, "no generated case for unit %s address %08x\n", unit, addr);
        std::exit(2);
    }
    ps2::Cpu c{};
    c.r[28].sd[0] = gp;
    c.r[29].sd[0] = sp;
    c.r[31].sd[0] = ra;
    c.budget = 100000000;
    for (int i = 0; i < 4; ++i) c.r[4 + i].w[0] = args[i];
    for (int i = 0; i < 3; ++i) c.r[8 + i].w[0] = extra[i];
    for (int i = 0; i < 3; ++i) c.f[12 + i] = fpu[i];
    ps2::g_return_sentinel = ra;
    fn(c, case_no, 0);
    if (c.pc != ra) {
        std::fprintf(stderr, "recomp unit %s %08x did not return to sentinel: pc=%08x\n", unit,
                     addr, c.pc);
        std::exit(2);
    }
    return c.r[2].w[0];
}

} // namespace kdverify

// Default decompiled-code boundary shims.  Tests may provide strong
// overrides for specialized trace expectations.
namespace kd {
namespace {
std::uint32_t g_sp = 0u;
} // namespace

std::uint8_t ld8(std::uint32_t addr) { return ps2::ld8(addr); }
void st8(std::uint32_t addr, std::uint8_t value) { ps2::st8(addr, value); }
std::uint16_t ld16(std::uint32_t addr) { return ps2::ld16(addr); }
void st16(std::uint32_t addr, std::uint16_t value) { ps2::st16(addr, value); }
std::uint32_t ld32(std::uint32_t addr) { return ps2::ld32(addr); }
void st32(std::uint32_t addr, std::uint32_t value) { ps2::st32(addr, value); }

std::uint32_t get_sp() { return g_sp; }
void set_sp(std::uint32_t sp) { g_sp = sp; }

__attribute__((weak)) void enable_interrupts() {
    kdverify::trace.push_back("INTS:1");
}

__attribute__((weak)) std::uint32_t syscall_setup_thread(
    std::uint32_t gp, std::uint32_t stack, std::uint32_t size,
    std::uint32_t args, std::uint32_t root) {
    kdverify::trace.push_back(
        "SYS_3C:" + kdverify::hex32(gp) + ":" + kdverify::hex32(stack) + ":" +
        kdverify::hex32(size) + ":" + kdverify::hex32(args) + ":" +
        kdverify::hex32(root));
    const std::uint32_t top =
        stack == 0xFFFFFFFFu ? ps2::kRamSize - 0x1000u : stack + size;
    return top - 0x2A0u;
}

__attribute__((weak)) void syscall_setup_heap(std::uint32_t start,
                                               std::uint32_t size) {
    kdverify::trace.push_back("SYS_3D:" + kdverify::hex32(start) + ":" +
                              kdverify::hex32(size));
}

__attribute__((weak)) void syscall_flush_cache(std::uint32_t mode) {
    kdverify::trace.push_back("SYS_64:" + kdverify::hex32(mode));
}

__attribute__((weak)) void syscall_exit(std::uint32_t code) {
    kdverify::trace.push_back("SYS_04:" + kdverify::hex32(code));
}

__attribute__((weak)) void syscall_exit_thread(std::uint32_t status) {
    kdverify::trace.push_back("SYS_23:" + kdverify::hex32(status));
}

__attribute__((weak)) void call_0014c754(std::uint32_t base, std::uint32_t size,
                                         std::uint32_t arg2, std::uint32_t arg3) {
    kdverify::trace.push_back("CALL_0014C754:" + kdverify::hex32(base) + ":" +
                              kdverify::hex32(size) + ":" + kdverify::hex32(arg2) +
                              ":" + kdverify::hex32(arg3));
}

__attribute__((weak)) void call_00146e90() {}

__attribute__((weak)) void call_001bcff0(std::uint32_t argc, std::uint32_t argv) {
    kdverify::trace.push_back("CALL_001BCFF0:" + kdverify::hex32(argc) + ":" +
                              kdverify::hex32(argv));
}

__attribute__((weak)) void call_00182b5c(std::uint32_t argc, std::uint32_t argv,
                                         std::uint32_t arg3) {
    kdverify::trace.push_back("CALL_00182B5C:" + kdverify::hex32(argc) + ":" +
                              kdverify::hex32(argv) + ":" + kdverify::hex32(arg3));
}

__attribute__((weak)) void call_001838b8() {
    kdverify::trace.push_back("CALL_001838B8");
}

__attribute__((weak)) void call_001824f4() {
    kdverify::trace.push_back("CALL_001824F4");
}

__attribute__((weak)) void call_001825bc() {
    kdverify::trace.push_back("CALL_001825BC");
}

__attribute__((weak)) void call_00182590() {
    kdverify::trace.push_back("CALL_00182590");
}

__attribute__((weak)) void call_001c7ed8(std::uint32_t handle, std::uint32_t ptr) {
    kdverify::trace.push_back("CALL_001C7ED8:" + kdverify::hex32(handle) + ":" +
                              kdverify::hex32(ptr));
}

__attribute__((weak)) std::uint32_t call_001c2fc0(std::uint32_t dst,
                                                    std::uint32_t fmt, ...) {
    kdverify::trace.push_back("CALL_001C2FC0:" + kdverify::hex32(dst) + ":" +
                              kdverify::hex32(fmt));
    return dst;
}

__attribute__((weak)) std::uint32_t call_001c3654(std::uint32_t dst,
                                                    std::uint32_t src) {
    kdverify::trace.push_back("CALL_001C3654:" + kdverify::hex32(dst) + ":" +
                              kdverify::hex32(src));
    return dst;
}

__attribute__((weak)) std::uint32_t call_0014c594(std::uint32_t size) {
    kdverify::trace.push_back("CALL_0014C594:" + kdverify::hex32(size));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_0014c5c8(std::uint32_t ptr) {
    kdverify::trace.push_back("CALL_0014C5C8:" + kdverify::hex32(ptr));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_00182860(std::uint32_t ptr,
                                                    std::uint32_t name) {
    kdverify::trace.push_back("CALL_00182860:" + kdverify::hex32(ptr) + ":" +
                              kdverify::hex32(name));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_00182d9c(std::uint32_t handle,
                                                    std::uint32_t path,
                                                    std::uint32_t mode) {
    kdverify::trace.push_back("CALL_00182D9C:" + kdverify::hex32(handle) + ":" +
                              kdverify::hex32(path) + ":" + kdverify::hex32(mode));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_00182df0(std::uint32_t handle) {
    kdverify::trace.push_back("CALL_00182DF0:" + kdverify::hex32(handle));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_00182d4c(std::uint32_t handle) {
    kdverify::trace.push_back("CALL_00182D4C:" + kdverify::hex32(handle));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_00132d30() {
    kdverify::trace.push_back("CALL_00132D30");
    return 0u;
}

__attribute__((weak)) std::uint32_t call_0010b2a8(std::uint32_t arg) {
    kdverify::trace.push_back("CALL_0010B2A8:" + kdverify::hex32(arg));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_00164760(std::uint32_t arg) {
    kdverify::trace.push_back("CALL_00164760:" + kdverify::hex32(arg));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_001326ac() {
    kdverify::trace.push_back("CALL_001326AC");
    return 0u;
}

__attribute__((weak)) std::uint32_t call_0013288c() {
    kdverify::trace.push_back("CALL_0013288C");
    return 0u;
}

__attribute__((weak)) std::uint32_t call_00168390(std::uint32_t arg) {
    kdverify::trace.push_back("CALL_00168390:" + kdverify::hex32(arg));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_0017ef54(std::uint32_t ptr,
                                                    std::uint32_t name) {
    kdverify::trace.push_back("CALL_0017EF54:" + kdverify::hex32(ptr) + ":" +
                              kdverify::hex32(name));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_0014d210() {
    kdverify::trace.push_back("CALL_0014D210");
    return 0u;
}

__attribute__((weak)) std::uint32_t call_0014c934(std::uint32_t alloc,
                                                    std::uint32_t elem,
                                                    std::uint32_t limit1,
                                                    std::uint32_t limit2,
                                                    std::uint32_t flags) {
    kdverify::trace.push_back("CALL_0014C934:" + kdverify::hex32(alloc) + ":" +
                              kdverify::hex32(elem) + ":" + kdverify::hex32(limit1) +
                              ":" + kdverify::hex32(limit2) + ":" +
                              kdverify::hex32(flags));
    return 0u;
}

__attribute__((weak)) void call_0014d2bc(std::uint32_t arg) {
    kdverify::trace.push_back("CALL_0014D2BC:" + kdverify::hex32(arg));
}

__attribute__((weak)) std::uint32_t call_0014d2dc() {
    kdverify::trace.push_back("CALL_0014D2DC");
    return 0u;
}

__attribute__((weak)) std::uint32_t call_0014cd30(std::uint32_t arena,
                                                    std::uint32_t size,
                                                    std::uint32_t align) {
    kdverify::trace.push_back("CALL_0014CD30:" + kdverify::hex32(arena) + ":" +
                              kdverify::hex32(size) + ":" + kdverify::hex32(align));
    return 0u;
}

__attribute__((weak)) void call_0014d238(std::uint32_t arg) {
    kdverify::trace.push_back("CALL_0014D238:" + kdverify::hex32(arg));
}

__attribute__((weak)) std::uint32_t call_0014ca24(std::uint32_t pool) {
    kdverify::trace.push_back("CALL_0014CA24:" + kdverify::hex32(pool));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_0014cb30(std::uint32_t pool,
                                                    std::uint32_t arg) {
    kdverify::trace.push_back("CALL_0014CB30:" + kdverify::hex32(pool) + ":" +
                              kdverify::hex32(arg));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_0014cc5c(std::uint32_t arg) {
    kdverify::trace.push_back("CALL_0014CC5C:" + kdverify::hex32(arg));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_001c3768(std::uint32_t arg) {
    kdverify::trace.push_back("CALL_001C3768:" + kdverify::hex32(arg));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_001c3510(std::uint32_t a,
                                                    std::uint32_t b) {
    kdverify::trace.push_back("CALL_001C3510:" + kdverify::hex32(a) + ":" +
                              kdverify::hex32(b));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_001c3a58(std::uint32_t a,
                                                    std::uint32_t b,
                                                    std::uint32_t c) {
    kdverify::trace.push_back("CALL_001C3A58:" + kdverify::hex32(a) + ":" +
                              kdverify::hex32(b) + ":" + kdverify::hex32(c));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_00182754(std::uint32_t a,
                                                    std::uint32_t b) {
    kdverify::trace.push_back("CALL_00182754:" + kdverify::hex32(a) + ":" +
                              kdverify::hex32(b));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_00191650(std::uint32_t meta,
                                                    std::uint32_t flags) {
    kdverify::trace.push_back("CALL_00191650:" + kdverify::hex32(meta) + ":" +
                              kdverify::hex32(flags));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_00191660(std::uint32_t obj) {
    kdverify::trace.push_back("CALL_00191660:" + kdverify::hex32(obj));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_001418a4(std::uint32_t a,
                                                   std::uint32_t b) {
    kdverify::trace.push_back("CALL_001418A4:" + kdverify::hex32(a) + ":" +
                              kdverify::hex32(b));
    return 0u;
}
__attribute__((weak)) std::uint32_t call_00183ae8(std::uint32_t obj) {
    kdverify::trace.push_back("CALL_00183AE8:" + kdverify::hex32(obj));
    return 0u;
}
__attribute__((weak)) std::uint32_t call_00183b14(std::uint32_t obj) {
    kdverify::trace.push_back("CALL_00183B14:" + kdverify::hex32(obj));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_vfs_meta_fn(std::uint32_t fn,
                                                       std::uint32_t a0,
                                                       std::uint32_t a1,
                                                       std::uint32_t a2) {
    kdverify::trace.push_back("CALL_VFS_META_FN:" + kdverify::hex32(fn) + ":" +
                              kdverify::hex32(a0) + ":" + kdverify::hex32(a1) +
                              ":" + kdverify::hex32(a2));
    return 0u;
}

__attribute__((weak)) std::uint32_t call_vfs_node_callback(
    std::uint32_t fn, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2) {
    kdverify::trace.push_back("CALL_VFS_NODE_CB:" + kdverify::hex32(fn) + ":" +
                              kdverify::hex32(a0) + ":" + kdverify::hex32(a1) +
                              ":" + kdverify::hex32(a2));
    return 0u;
}

[[noreturn]] __attribute__((weak)) void trap_001c0ef0() {
    std::fprintf(stderr, "trap_001c0ef0 hit\n");
    std::exit(4);
}
} // namespace kd
