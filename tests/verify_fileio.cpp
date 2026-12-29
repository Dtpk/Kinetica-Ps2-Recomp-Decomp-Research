// @units: 0021 000C 000B
// @unit-impl: 0021 000C
// Oracle checks for File I/O / WAD helper functions:
// VFS leaves/wrappers (unit_0021), doubly-linked unlink, Tweak.txt buffer init,
// and the WAD level path helper 0012F448 (unit_000B).
#include "ps2_verify.hpp"
#include "kd_mem.h"
#include "vfs_helpers.h"
#include "wad_helpers.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>

using namespace kdverify;

namespace {
std::uint32_t g_alloc_ptr = 0x00300000u;
std::uint32_t g_open_result = 0u;

constexpr std::uint32_t kStackBuf = 0x00100000u - 560u; // 00185318 frame
constexpr std::uint32_t kWadBuf = 0x00100000u - 176u;   // 0012F448 frame
// Scratch allocator bump counter used by the deterministic 0014CA24 stub.
// clear_mem() zeroes it before every check, so oracle and decompiled runs see
// the same allocation sequence and distinct allocations within a single run.
constexpr std::uint32_t kAllocBumpScratch = 0x005FF000u;
constexpr std::uint32_t kObj = 0x00310000u;
constexpr std::uint32_t kObj2 = 0x00320000u;
constexpr std::uint32_t kPathA = 0x00200080u;
constexpr std::uint32_t kPathB = 0x002000C0u;
constexpr std::uint32_t kLexeme = 0x00200100u;
constexpr std::uint32_t kStrAlpha = 0x00200200u;
constexpr std::uint32_t kStrBeta = 0x00200220u;
constexpr std::uint32_t kStrGamma = 0x00200240u;
constexpr std::uint32_t kStrOmega = 0x00200260u;
constexpr std::uint32_t kStrZero = 0x00200280u;
constexpr std::uint32_t kListHead = 0x00330000u;
constexpr std::uint32_t kListHead2 = 0x00331200u;
constexpr std::uint32_t kListNode1 = 0x00330100u;
constexpr std::uint32_t kListNode2 = 0x00330200u;
constexpr std::uint32_t kListNode3 = 0x00330300u;
constexpr std::uint32_t kListNode4 = 0x00330400u;
constexpr std::uint32_t kMeta1 = 0x00331000u;
constexpr std::uint32_t kMeta2 = 0x00331100u;
constexpr std::uint32_t kDstBuf = 0x00332000u;

std::string read_cstr(std::uint32_t addr) {
    std::string s;
    for (std::uint32_t i = 0; i < 512u; ++i) {
        const std::uint8_t ch = ps2::ld8(addr + i);
        if (ch == 0u) break;
        s.push_back(static_cast<char>(ch));
    }
    return s;
}

void write_bytes(std::uint32_t addr, const void *data, std::size_t n) {
    const auto *p = static_cast<const std::uint8_t *>(data);
    for (std::size_t i = 0; i < n; ++i) ps2::st8(addr + static_cast<std::uint32_t>(i), p[i]);
}

void write_cstr(std::uint32_t addr, const char *s) {
    write_bytes(addr, s, std::strlen(s) + 1u);
}

void fill32(std::uint32_t addr, std::uint32_t count, std::uint32_t value) {
    for (std::uint32_t i = 0; i < count; ++i) {
        ps2::st8(addr + i, static_cast<std::uint8_t>((value >> ((i & 3u) * 8u)) & 0xFFu));
    }
}

void setup_fileio_strings() {
    write_cstr(0x001E87A0u, "");
    write_cstr(0x001E89A0u, "");
    write_cstr(0x001F1B40u, "change directory");
    write_cstr(0x001F1B58u, "delete file/directory");
    write_cstr(0x001F1B70u, "create symlink/hardlink");
    write_cstr(0x001FF808u, "make directory");
    write_cstr(0x001FF818u, "create file");
    write_cstr(0x001FF828u, "create file p1");
    write_cstr(0x001FF838u, "execute file");
    write_cstr(0x001FF848u, "(%s) -> (%s)");
    write_cstr(0x001FF858u, "delete group\n");
    write_cstr(0x001FF868u, "SOMEGROUP");
    write_cstr(0x001FF878u, "getTweakPtr");
    write_cstr(0x001FF118u, "/");
    write_cstr(0x001FF120u, "..");
    write_cstr(0x001FF7E0u, "Tweak.txt");
    write_cstr(0x001FF888u, ".PROCESS");
    write_cstr(0x001F05D8u, "WAD/level_%02d.wad");
    write_cstr(0x001F0638u, "WAD/level_%02d.WAD");
    write_cstr(0x001FE0F0u, "Loading");
    write_cstr(0x001FE150u, "WAD/pre.WAD");
    write_cstr(0x001FE160u, "WAD/bikes.WAD");
    write_cstr(0x001FE170u, "WAD/hud_2ph.WAD");
    write_cstr(0x001FE180u, "WAD/hud_2pv.WAD");
    write_cstr(0x001FE190u, "WAD/hud_1p.WAD");
    write_cstr(0x001FE788u, "DB_WAD");
    write_cstr(0x001EF938u, "/Projects/Dynamo");
    write_cstr(0x001FEBC8u, " ");
    write_cstr(0x001FEBE8u, "%s");
    write_cstr(0x001FEF30u, "%s/%s");
    write_cstr(0x001FF920u, "/%s");
    write_cstr(0x001FF7F8u, "%s/");
    write_cstr(0x001F1B28u, "Virtual File System 0.6");
    write_bytes(0x001F1480u, "Virtual File System 0.4", 24u);
    write_cstr(kPathA, "levels/alpha");
    write_cstr(kPathB, "beta/dest");
    write_cstr(kLexeme, "arg/string");
    write_cstr(0x001E86F0u, "group-one");
}

void setup_vfs_object() {
    w32(0x001FF7D4u, kObj);
    fill32(kObj, 4u, 0u);
    w32(kObj + 0x00u, kListHead);
    w32(kObj + 0x04u, kListNode1);
    w32(kObj + 0x08u, 0u);
    w32(kListHead, 0u);
    fill32(kListNode1, 6u, 0u);
    fill32(kObj2, 4u, 0u);
}

void fill_name_buffers() {
    for (std::uint32_t i = 0; i < 64u; ++i) {
        ps2::st8(0x001E87A0u + i, static_cast<std::uint8_t>(0xA0u + (i & 15u)));
        ps2::st8(0x001E89A0u + i, static_cast<std::uint8_t>(0xB0u + (i & 15u)));
    }
}

} // namespace

namespace gen {
void unit_0021_impl(ps2::Cpu &c, std::uint32_t entry, std::uint32_t depth);
void unit_000C_impl(ps2::Cpu &c, std::uint32_t entry, std::uint32_t depth);

void unit_0002(ps2::Cpu &c, std::uint32_t entry, std::uint32_t) {
    switch (entry) {
    case 195u: // 0010B2A8
        c.r[2].w[0] = kd::call_0010b2a8(c.r[4].w[0]);
        break;
    default:
        kdverify::unexpected_unit("0002", entry);
    }
    c.pc = c.r[31].w[0];
}

void unit_0019(ps2::Cpu &c, std::uint32_t entry, std::uint32_t) {
    switch (entry) {
    case 38u: // 00164760
        c.r[2].w[0] = kd::call_00164760(c.r[4].w[0]);
        break;
    default:
        kdverify::unexpected_unit("0019", entry);
    }
    c.pc = c.r[31].w[0];
}

void unit_001A(ps2::Cpu &c, std::uint32_t entry, std::uint32_t) {
    switch (entry) {
    case 21u: // 00168390
        c.r[2].w[0] = kd::call_00168390(c.r[4].w[0]);
        break;
    default:
        kdverify::unexpected_unit("001A", entry);
    }
    c.pc = c.r[31].w[0];
}

void unit_001F(ps2::Cpu &c, std::uint32_t entry, std::uint32_t) {
    switch (entry) {
    case 298u: // 0017EF54
        c.r[2].w[0] = kd::call_0017ef54(c.r[4].w[0], c.r[5].w[0]);
        break;
    default:
        kdverify::unexpected_unit("001F", entry);
    }
    c.pc = c.r[31].w[0];
}

void unit_0010(ps2::Cpu &c, std::uint32_t entry, std::uint32_t) {
    switch (entry) {
    case 173u: // 001418A4
        c.r[2].w[0] = kd::call_001418a4(c.r[4].w[0], c.r[5].w[0]);
        break;
    default:
        kdverify::unexpected_unit("0010", entry);
    }
    c.pc = c.r[31].w[0];
}

void unit_0013(ps2::Cpu &c, std::uint32_t entry, std::uint32_t) {
    switch (entry) {
    case 15u: // 0014C594
        c.r[2].w[0] = kd::call_0014c594(c.r[4].w[0]);
        break;
    case 18u: // 0014C5C8
        c.r[2].w[0] = kd::call_0014c5c8(c.r[4].w[0]);
        break;
    case 26u: // 0014C754
        kd::call_0014c754(c.r[4].w[0], c.r[5].w[0], c.r[6].w[0], c.r[7].w[0]);
        c.r[2].w[0] = c.r[4].w[0];
        break;
    case 33u: // 0014C934
        c.r[2].w[0] = kd::call_0014c934(c.r[4].w[0], c.r[5].w[0],
                                         c.r[6].w[0], c.r[7].w[0],
                                         c.r[8].w[0]);
        break;
    case 36u: // 0014CA24
        c.r[2].w[0] = kd::call_0014ca24(c.r[4].w[0]);
        break;
    case 39u: // 0014CB30
        c.r[2].w[0] = kd::call_0014cb30(c.r[4].w[0], c.r[5].w[0]);
        break;
    case 48u: // 0014CC5C
        c.r[2].w[0] = kd::call_0014cc5c(c.r[4].w[0]);
        break;
    case 50u: // 0014CD30
        c.r[2].w[0] = kd::call_0014cd30(c.r[4].w[0], c.r[5].w[0],
                                        c.r[6].w[0]);
        break;
    case 67u: // 0014D210
        c.r[2].w[0] = kd::call_0014d210();
        break;
    case 68u: // 0014D238
        kd::call_0014d238(c.r[4].w[0]);
        c.r[2].w[0] = 0u;
        break;
    case 69u: // 0014D2BC
        kd::call_0014d2bc(c.r[4].w[0]);
        c.r[2].w[0] = 0u;
        break;
    case 70u: // 0014D2DC
        c.r[2].w[0] = kd::call_0014d2dc();
        break;
    default:
        kdverify::unexpected_unit("0013", entry);
    }
    c.pc = c.r[31].w[0];
}

void unit_0020(ps2::Cpu &c, std::uint32_t entry, std::uint32_t) {
    switch (entry) {
    case 319u: // 00182860
        c.r[2].w[0] = kd::call_00182860(c.r[4].w[0], c.r[5].w[0]);
        break;
    case 368u: // 00182D9C
        c.r[2].w[0] = kd::call_00182d9c(c.r[4].w[0], c.r[5].w[0], c.r[6].w[0]);
        break;
    case 365u: // 00182D4C
        c.r[2].w[0] = kd::call_00182d4c(c.r[4].w[0]);
        break;
    case 372u: // 00182DF0
        c.r[2].w[0] = kd::call_00182df0(c.r[4].w[0]);
        break;
    case 304u: // 00182754
        c.r[2].w[0] = kd::call_00182754(c.r[4].w[0], c.r[5].w[0]);
        break;
    case 461u: // 00183AE8
        c.r[2].w[0] = kd::call_00183ae8(c.r[4].w[0]);
        break;
    case 462u: // 00183B14
        c.r[2].w[0] = kd::call_00183b14(c.r[4].w[0]);
        break;
    default:
        kdverify::unexpected_unit("0020", entry);
    }
    c.pc = c.r[31].w[0];
}

void unit_0024(ps2::Cpu &c, std::uint32_t entry, std::uint32_t) {
    switch (entry) {
    case 159u: // 00191650
        c.r[2].w[0] = kd::call_00191650(c.r[4].w[0], c.r[5].w[0]);
        break;
    case 161u: // 00191660
        c.r[2].w[0] = kd::call_00191660(c.r[4].w[0]);
        break;
    default:
        kdverify::unexpected_unit("0024", entry);
    }
    c.pc = c.r[31].w[0];
}

void unit_0030(ps2::Cpu &c, std::uint32_t entry, std::uint32_t) {
    switch (entry) {
    case 255u: // 001C2FC0
        c.r[2].w[0] = kd::call_001c2fc0(c.r[4].w[0], c.r[5].w[0],
                                         c.r[6].w[0], c.r[7].w[0]);
        break;
    case 281u: // 001C3654
        c.r[2].w[0] = kd::call_001c3654(c.r[4].w[0], c.r[5].w[0]);
        break;
    case 285u: // 001C3768
        c.r[2].w[0] = kd::call_001c3768(c.r[4].w[0]);
        break;
    case 277u: // 001C3510
        c.r[2].w[0] = kd::call_001c3510(c.r[4].w[0], c.r[5].w[0]);
        break;
    case 294u: // 001C3A58
        c.r[2].w[0] = kd::call_001c3a58(c.r[4].w[0], c.r[5].w[0],
                                         c.r[6].w[0]);
        break;
    default:
        kdverify::unexpected_unit("0030", entry);
    }
    c.pc = c.r[31].w[0];
}

// unit_000C dispatcher: decompiled WAD helpers run the generated body;
// undecompiled same-unit boundaries are matched traced stubs.
void unit_000C(ps2::Cpu &c, std::uint32_t entry, std::uint32_t depth) {
    switch (entry) {
    case 28u:  // 001302EC
    case 425u: // 00132EA4
        unit_000C_impl(c, entry, depth);
        return;
    case 409u: // 00132D30
        c.r[2].w[0] = kd::call_00132d30();
        break;
    case 354u: // 001326AC
        c.r[2].w[0] = kd::call_001326ac();
        break;
    case 374u: // 0013288C
        c.r[2].w[0] = kd::call_0013288c();
        break;
    default:
        kdverify::unexpected_unit("000C", entry);
    }
    c.pc = c.r[31].w[0];
}

// unit_0021 dispatcher: decompiled leaves/wrappers run the generated body;
// undecompiled same-unit VFS methods are opaque boundaries with matched stubs.
void unit_0021(ps2::Cpu &c, std::uint32_t entry, std::uint32_t depth) {
    switch (entry) {
    case 38u:  // 00184488
    case 42u:  // 00184540
    case 46u:  // 001845FC
    case 50u:  // 001846B8
    case 55u:  // 0018471C
    case 56u:  // 00184758
    case 58u:  // 0018477C
    case 60u:  // 00184798
    case 66u:  // 0018483C
    case 72u:  // 001848E4
    case 73u:  // 00184928
    case 74u:  // 00184960
    case 76u:  // 00184998
    case 79u:  // 00184A14
    case 81u:  // 00184A34
    case 94u:  // 00184AFC
    case 98u:  // 00184B5C
    case 111u: // 00184D2C
    case 113u: // 00184D88
    case 114u: // 00184DBC
    case 122u: // 00184E7C
    case 126u: // 00184EE4
    case 129u: // 00184F34
    case 134u: // 00184FC4
    case 135u: // 00184FD4
    case 136u: // 00184FFC
    case 137u: // 0018500C
    case 138u: // 00185014
    case 140u: // 00185038
    case 143u: // 0018505C
    case 146u: // 00185088
    case 149u: // 001850C4
    case 152u: // 00185100
    case 153u: // 00185110
    case 156u: // 0018516C
    case 159u: // 001851D8
    case 162u: // 00185254
    case 165u: // 00185290
    case 167u: // 001852B8
    case 170u: // 001852F8
    case 172u: // 00185318
    case 176u: // 00185388
    case 180u: // 001853D8
    case 183u: // 00185414
    case 187u: // 001854D0
    case 211u: // 00185800
    case 191u: // 00185578
    case 194u: // 001855B8
    case 200u: // 0018563C
    case 207u: // 00185780
    case 205u: // 00185730
    case 237u: // 00185A70
    case 239u: // 00185A9C
    case 241u: // 00185AC4
    case 246u: // 00185BA4
    case 251u: // 00185C2C
    case 253u: // 00185C54
    case 255u: // 00185CA0
    case 258u: // 00185D54
    case 260u: // 00185DC8
    case 263u: // 00185E44
    case 264u: // 00185E90 handler
    case 265u: // 00185EA0 handler
    case 266u: // 00185EB4 handler
    case 267u: // 00185EC4 handler
    case 268u: // 00185ED8 handler
    case 269u: // 00185EE8 handler
    case 270u: // 00185EFC handler
    case 271u: // 00185F0C handler
    case 272u: // 00185F24 handler
    case 273u: // 00185F34 handler
    case 274u: // 00185F6C
    case 279u: // 00185FC4
    case 286u: // 0018605C
    case 292u: // 00186100
    case 298u: // 001861B0
    case 307u: // 0018627C
    case 313u: // 001862F4
    case 315u: // 00186310
    case 338u: // 00186548
    case 318u: // 00186348
    case 322u: // 001863A0
    case 324u: // 001863E0
    case 332u: // 00186498
    case 359u: // 0018674C
    case 361u: // 00186778
    case 364u: // 001867C8
    case 367u: // 00186814
    case 375u: // 001868D8
    case 378u: // 00186930
    case 380u: // 00186968
    case 382u: // 00186998
    case 385u: // 001869EC
    case 394u: // 00186AA8
        unit_0021_impl(c, entry, depth);
        return;
    default:
        kdverify::unexpected_unit("0021", entry);
    }
    c.pc = c.r[31].w[0];
}
} // namespace gen

namespace kdverify {
void dispatch_hook(ps2::Cpu &c, const char *unit, std::uint32_t entry,
                   std::uint32_t depth) {
    if (std::strcmp(unit, "0021") == 0) {
        gen::unit_0021(c, entry, depth);
        return;
    }
    if (std::strcmp(unit, "000C") == 0) {
        gen::unit_000C(c, entry, depth);
        return;
    }
    unexpected_unit(unit, entry);
}
} // namespace kdverify

namespace kd {
// Strong boundary stubs for test-injected returns/traces.
std::uint32_t call_001c2fc0(std::uint32_t dst, std::uint32_t fmt, ...) {
    std::va_list ap;
    va_start(ap, fmt);
    if (fmt == 0x001F05D8u) { // "WAD/level_%02d.wad"
        const unsigned int level = va_arg(ap, unsigned int);
        char buf[176];
        std::snprintf(buf, sizeof buf, "WAD/level_%02d.wad", static_cast<int>(level));
        write_bytes(dst, buf, std::strlen(buf) + 1u);
        kdverify::trace.push_back("CALL_001C2FC0:" + kdverify::hex32(dst) + ":" +
                                  kdverify::hex32(fmt) + ":" + kdverify::hex32(level));
        va_end(ap);
        return dst;
    }
    if (fmt == 0x001F0638u) { // "WAD/level_%02d.WAD"
        const unsigned int level = va_arg(ap, unsigned int);
        char buf[176];
        std::snprintf(buf, sizeof buf, "WAD/level_%02d.WAD",
                      static_cast<int>(level));
        write_bytes(dst, buf, std::strlen(buf) + 1u);
        kdverify::trace.push_back("CALL_001C2FC0:" + kdverify::hex32(dst) + ":" +
                                  kdverify::hex32(fmt) + ":" + kdverify::hex32(level));
        va_end(ap);
        return dst;
    }
    if (fmt == 0x001FEBC8u) { // " "
        const unsigned int a = va_arg(ap, unsigned int);
        write_bytes(dst, " ", 2u);
        kdverify::trace.push_back("CALL_001C2FC0:" + kdverify::hex32(dst) + ":" +
                                  kdverify::hex32(fmt) + ":" + kdverify::hex32(a));
        va_end(ap);
        return dst;
    }
    if (fmt == 0x001FEBE8u) { // "%s"
        const unsigned int a = va_arg(ap, unsigned int);
        const std::string sa = read_cstr(a);
        write_bytes(dst, sa.c_str(), sa.size() + 1u);
        kdverify::trace.push_back("CALL_001C2FC0:" + kdverify::hex32(dst) + ":" +
                                  kdverify::hex32(fmt) + ":" + kdverify::hex32(a));
        va_end(ap);
        return dst;
    }
    if (fmt == 0x001FF7F8u) { // "%s/"
        const unsigned int a = va_arg(ap, unsigned int);
        const std::string sa = read_cstr(a) + "/";
        write_bytes(dst, sa.c_str(), sa.size() + 1u);
        kdverify::trace.push_back("CALL_001C2FC0:" + kdverify::hex32(dst) + ":" +
                                  kdverify::hex32(fmt) + ":" + kdverify::hex32(a));
        va_end(ap);
        return dst;
    }
    if (fmt == 0x001FEF30u) { // "%s/%s"
        const unsigned int a = va_arg(ap, unsigned int);
        const unsigned int b = va_arg(ap, unsigned int);
        const std::string sa = read_cstr(a);
        const std::string sb = read_cstr(b);
        char buf[512];
        std::snprintf(buf, sizeof buf, "%s/%s", sa.c_str(), sb.c_str());
        write_bytes(dst, buf, std::strlen(buf) + 1u);
        kdverify::trace.push_back("CALL_001C2FC0:" + kdverify::hex32(dst) + ":" +
                                  kdverify::hex32(fmt) + ":" + kdverify::hex32(a) + ":" +
                                  kdverify::hex32(b));
        va_end(ap);
        return dst;
    }
    if (fmt == 0x001F1C70u) { // "/System/Resource/%s"
        const unsigned int a = va_arg(ap, unsigned int);
        const std::string sa = "/System/Resource/" + read_cstr(a);
        write_bytes(dst, sa.c_str(), sa.size() + 1u);
        kdverify::trace.push_back("CALL_001C2FC0:" + kdverify::hex32(dst) + ":" +
                                  kdverify::hex32(fmt) + ":" + kdverify::hex32(a));
        va_end(ap);
        return dst;
    }
    if (fmt == 0x001FF920u) { // "/%s"
        const unsigned int a = va_arg(ap, unsigned int);
        const std::string sa = "/" + read_cstr(a);
        write_bytes(dst, sa.c_str(), sa.size() + 1u);
        kdverify::trace.push_back("CALL_001C2FC0:" + kdverify::hex32(dst) + ":" +
                                  kdverify::hex32(fmt) + ":" + kdverify::hex32(a));
        va_end(ap);
        return dst;
    }
    static const std::pair<std::uint32_t, const char *> kStatusFmts[] = {
        {0x001FF8F8u, "----"}, {0x001FF900u, "EXEC"},
        {0x001FF908u, "VIEW"}, {0x001FF910u, " DIR"},
        {0x001FF918u, " TWK"}};
    for (const auto &[addr, text] : kStatusFmts) {
        if (fmt == addr) {
            const unsigned int a = va_arg(ap, unsigned int);
            write_bytes(dst, text, std::strlen(text) + 1u);
            kdverify::trace.push_back("CALL_001C2FC0:" + kdverify::hex32(dst) + ":" +
                                      kdverify::hex32(fmt) + ":" + kdverify::hex32(a));
            va_end(ap);
            return dst;
        }
    }
    if (fmt == 0x001FF848u) { // "(%s) -> (%s)"
        const unsigned int a = va_arg(ap, unsigned int);
        const unsigned int b = va_arg(ap, unsigned int);
        const std::string sa = read_cstr(a);
        const std::string sb = read_cstr(b);
        char buf[512];
        std::snprintf(buf, sizeof buf, "(%s) -> (%s)", sa.c_str(), sb.c_str());
        write_bytes(dst, buf, std::strlen(buf) + 1u);
        kdverify::trace.push_back("CALL_001C2FC0:" + kdverify::hex32(dst) + ":" +
                                  kdverify::hex32(fmt) + ":" + kdverify::hex32(a) + ":" +
                                  kdverify::hex32(b));
        va_end(ap);
        return dst;
    }
    kdverify::trace.push_back("CALL_001C2FC0:" + kdverify::hex32(dst) + ":" +
                              kdverify::hex32(fmt));
    va_end(ap);
    return dst;
}

std::uint32_t call_001c3654(std::uint32_t dst, std::uint32_t src) {
    kdverify::trace.push_back("CALL_001C3654:" + kdverify::hex32(dst) + ":" +
                              kdverify::hex32(src));
    const std::string s = read_cstr(src);
    write_bytes(dst, s.c_str(), s.size() + 1u);
    return dst;
}

std::uint32_t call_0014c594(std::uint32_t size) {
    kdverify::trace.push_back("CALL_0014C594:" + kdverify::hex32(size));
    return g_alloc_ptr;
}

std::uint32_t call_0014c5c8(std::uint32_t ptr) {
    kdverify::trace.push_back("CALL_0014C5C8:" + kdverify::hex32(ptr));
    return 0u;
}

std::uint32_t call_00182860(std::uint32_t ptr, std::uint32_t name) {
    kdverify::trace.push_back("CALL_00182860:" + kdverify::hex32(ptr) + ":" +
                              kdverify::hex32(name));
    return 0u;
}

std::uint32_t call_00182d9c(std::uint32_t handle, std::uint32_t path,
                            std::uint32_t mode) {
    kdverify::trace.push_back("CALL_00182D9C:" + kdverify::hex32(handle) + ":" +
                              kdverify::hex32(path) + ":" + kdverify::hex32(mode));
    return g_open_result;
}

std::uint32_t call_00182df0(std::uint32_t handle) {
    kdverify::trace.push_back("CALL_00182DF0:" + kdverify::hex32(handle));
    return 0u;
}
std::uint32_t call_00182d4c(std::uint32_t handle) {
    kdverify::trace.push_back("CALL_00182D4C:" + kdverify::hex32(handle));
    return 0x100u + ((handle >> 4u) & 0x3Fu);
}
std::uint32_t call_00132d30() {
    kdverify::trace.push_back("CALL_00132D30");
    return 0u;
}
std::uint32_t call_0010b2a8(std::uint32_t arg) {
    kdverify::trace.push_back("CALL_0010B2A8:" + kdverify::hex32(arg));
    return 0x0C000000u ^ arg;
}
std::uint32_t call_00164760(std::uint32_t arg) {
    kdverify::trace.push_back("CALL_00164760:" + kdverify::hex32(arg));
    return 0u;
}
std::uint32_t call_001326ac() {
    kdverify::trace.push_back("CALL_001326AC");
    return 0x11112222u;
}
std::uint32_t call_0013288c() {
    kdverify::trace.push_back("CALL_0013288C");
    return 0x33334444u;
}
std::uint32_t call_00168390(std::uint32_t arg) {
    kdverify::trace.push_back("CALL_00168390:" + kdverify::hex32(arg));
    return 0u;
}
std::uint32_t call_0017ef54(std::uint32_t ptr, std::uint32_t name) {
    kdverify::trace.push_back("CALL_0017EF54:" + kdverify::hex32(ptr) + ":" +
                              kdverify::hex32(name));
    return (ptr & 1u) != 0u ? ptr : 0u;
}

std::uint32_t call_0014d210() {
    kdverify::trace.push_back("CALL_0014D210");
    return 0x00400000u;
}
std::uint32_t call_0014c934(std::uint32_t alloc, std::uint32_t elem,
                            std::uint32_t limit1, std::uint32_t limit2,
                            std::uint32_t flags) {
    kdverify::trace.push_back("CALL_0014C934:" + kdverify::hex32(alloc) + ":" +
                              kdverify::hex32(elem) + ":" + kdverify::hex32(limit1) +
                              ":" + kdverify::hex32(limit2) + ":" +
                              kdverify::hex32(flags));
    return 0x00410000u + (elem << 8u);
}
void call_0014d2bc(std::uint32_t arg) {
    kdverify::trace.push_back("CALL_0014D2BC:" + kdverify::hex32(arg));
}
std::uint32_t call_0014d2dc() {
    kdverify::trace.push_back("CALL_0014D2DC");
    return 0x00420000u;
}
std::uint32_t call_0014cd30(std::uint32_t arena, std::uint32_t size,
                            std::uint32_t align) {
    kdverify::trace.push_back("CALL_0014CD30:" + kdverify::hex32(arena) + ":" +
                              kdverify::hex32(size) + ":" + kdverify::hex32(align));
    if (size == 0x00124F80u) return 0x00600000u;
    if (size == 4u) return 0x00800000u;
    if (size == 312u) return 0x00800100u;
    return 0x00810000u + ((size * 8u) & 0xFFFu);
}
void call_0014d238(std::uint32_t arg) {
    kdverify::trace.push_back("CALL_0014D238:" + kdverify::hex32(arg));
}
std::uint32_t call_0014ca24(std::uint32_t pool) {
    kdverify::trace.push_back("CALL_0014CA24:" + kdverify::hex32(pool));
    const std::uint32_t n = ps2::ld32(kAllocBumpScratch);
    ps2::st32(kAllocBumpScratch, n + 1u);
    return 0x00480000u + (pool & 0xFFFu) + n * 0x1000u;
}
std::uint32_t call_0014cb30(std::uint32_t pool, std::uint32_t arg) {
    kdverify::trace.push_back("CALL_0014CB30:" + kdverify::hex32(pool) + ":" +
                              kdverify::hex32(arg));
    return 0x00490000u + ((pool ^ arg) & 0xFFFFu);
}
std::uint32_t call_001c3768(std::uint32_t arg) {
    kdverify::trace.push_back("CALL_001C3768:" + kdverify::hex32(arg));
    if (arg < ps2::kRamSize - 16u) {
        const std::string text = read_cstr(arg);
        if (text == "zero") return 0u;
    }
    return arg;
}
std::uint32_t call_001c3510(std::uint32_t a, std::uint32_t b) {
    kdverify::trace.push_back("CALL_001C3510:" + kdverify::hex32(a) + ":" +
                              kdverify::hex32(b));
    for (std::uint32_t i = 0; i < 4096u; ++i) {
        const std::uint8_t ba = ps2::ld8(a + i);
        const std::uint8_t bb = ps2::ld8(b + i);
        if (static_cast<std::int8_t>(ba) != static_cast<std::int8_t>(bb)) {
            return static_cast<std::uint32_t>(ba) -
                   static_cast<std::uint32_t>(bb);
        }
        if (ba == 0u) return 0u;
    }
    return 0u;
}
std::uint32_t call_001c3a58(std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    kdverify::trace.push_back("CALL_001C3A58:" + kdverify::hex32(a) + ":" +
                              kdverify::hex32(b) + ":" + kdverify::hex32(c));
    return a ^ b ^ c;
}
std::uint32_t call_00182754(std::uint32_t a, std::uint32_t b) {
    kdverify::trace.push_back("CALL_00182754:" + kdverify::hex32(a) + ":" +
                              kdverify::hex32(b));
    return 0x0B000000u | ((a ^ b) & 0xFFFFu);
}
std::uint32_t call_001418a4(std::uint32_t a, std::uint32_t b) {
    kdverify::trace.push_back("CALL_001418A4:" + kdverify::hex32(a) + ":" +
                              kdverify::hex32(b));
    return 0u;
}
std::uint32_t call_00183ae8(std::uint32_t obj) {
    kdverify::trace.push_back("CALL_00183AE8:" + kdverify::hex32(obj));
    const std::uint32_t index = ps2::ld32(obj);
    const std::uint32_t base = 0x001E6F00u + index * 384u;
    const std::uint32_t a = ps2::ld32(base + 40u);
    const std::uint32_t b = ps2::ld32(base + 44u);
    return (b ^ a) & a;
}
std::uint32_t call_00183b14(std::uint32_t obj) {
    kdverify::trace.push_back("CALL_00183B14:" + kdverify::hex32(obj));
    const std::uint32_t index = ps2::ld32(obj);
    return ps2::ld32(0x001E6F00u + index * 384u + 40u);
}
std::uint32_t call_vfs_meta_fn(std::uint32_t fn, std::uint32_t a0,
                               std::uint32_t a1, std::uint32_t a2) {
    kdverify::trace.push_back("CALL_VFS_NODE_CB:" + kdverify::hex32(fn) + ":" +
                              kdverify::hex32(a0) + ":" + kdverify::hex32(a1) +
                              ":" + kdverify::hex32(a2));
    if (fn == 0x00190000u) ps2::st16(a0, static_cast<std::uint16_t>(3u));
    return 0u;
}
} // namespace kd

namespace ps2 {
// Strong override for indirect VFS callbacks (e.g. 0018563C tag-4 handler).
void call(Cpu &c, std::uint32_t target, std::uint32_t) {
    kdverify::trace.push_back(
        "CALL_VFS_NODE_CB:" + kdverify::hex32(target) + ":" +
        kdverify::hex32(c.r[4].w[0]) + ":" + kdverify::hex32(c.r[5].w[0]) +
        ":" + kdverify::hex32(c.r[6].w[0]));
    if (target == 0x00190000u)
        ps2::st16(c.r[4].w[0], static_cast<std::uint16_t>(3u));
    c.r[2].w[0] = 0u;
    c.pc = c.r[31].w[0];
}
} // namespace ps2

int main() {
    int checks = 0, failures = 0;
    auto run = [&](const char *name, const char *unit, ps2::UnitFn fn, std::uint32_t addr,
                   std::array<std::uint32_t, 4> args, auto setup, auto decomp, bool check_ret,
                   std::initializer_list<std::pair<std::uint32_t, std::uint32_t>> ranges,
                   std::array<std::uint32_t, 3> extra = {0u, 0u, 0u},
                   std::uint32_t sp = 0x00100000u,
                   std::array<std::uint32_t, 3> fpu = {0u, 0u, 0u}) {
        kd::set_sp(sp);
        ++checks;
        if (!check_case(name, unit, fn, addr, args, setup, decomp, check_ret, ranges,
                        0x002039F0u, sp, 0x00123450u, extra, fpu))
            ++failures;
    };

    auto setup_common = []() {
        setup_fileio_strings();
        setup_vfs_object();
        fill_name_buffers();
    };

    // ---- VFS flag leaves ----
    run("00184fc4 flag one", "0021", gen::unit_0021, 0x00184FC4u, {0, 0, 0, 0},
        []() { w32(0x001FF7FCu, 1u); },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_flag_is_one();
        },
        true, {{0x001FF7FCu, 4}});

    run("00184fc4 flag zero", "0021", gen::unit_0021, 0x00184FC4u, {0, 0, 0, 0},
        []() { w32(0x001FF7FCu, 0u); },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_flag_is_one();
        },
        true, {{0x001FF7FCu, 4}});

    run("00184fc4 flag two", "0021", gen::unit_0021, 0x00184FC4u, {0, 0, 0, 0},
        []() { w32(0x001FF7FCu, 2u); },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_flag_is_one();
        },
        true, {{0x001FF7FCu, 4}});

    run("00184fd4 set one", "0021", gen::unit_0021, 0x00184FD4u, {1u, 0, 0, 0},
        []() { fill32(0x001FF7FCu, 4u, 0xAAAAAAAAu); },
        [](std::uint32_t v, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_set_flag_if_one(v);
        },
        true, {{0x001FF7FCu, 4}});

    run("00184fd4 set other clears", "0021", gen::unit_0021, 0x00184FD4u,
        {0xFFFFFFFFu, 0, 0, 0},
        []() { w32(0x001FF7FCu, 1u); },
        [](std::uint32_t v, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_set_flag_if_one(v);
        },
        true, {{0x001FF7FCu, 4}});

    // ---- no-op leaves ----
    run("00184ffc noop", "0021", gen::unit_0021, 0x00184FFCu, {0xDEADu, 0, 0, 0},
        []() { w32(0x001FF7FCu, 0x12345678u); },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::vfs_noop_00184ffc();
            return 0u;
        },
        false, {{0x001FF7FCu, 4}});

    run("0018500c noop", "0021", gen::unit_0021, 0x0018500Cu, {0xBEEFu, 0, 0, 0},
        []() { w32(0x001FF7FCu, 0x87654321u); },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::vfs_noop_0018500c();
            return 0u;
        },
        false, {{0x001FF7FCu, 4}});

    // ---- name-buffer copy helpers ----
    run("00185014 copy name buffer A", "0021", gen::unit_0021, 0x00185014u,
        {kPathA, 0, 0, 0}, setup_common,
        [](std::uint32_t src, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_copy_name_a(src);
        },
        true, {{0x001E87A0u, 64}, {0x001E89A0u, 64}});

    run("00185038 copy name buffer B", "0021", gen::unit_0021, 0x00185038u,
        {kPathB, 0, 0, 0}, setup_common,
        [](std::uint32_t src, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_copy_name_b(src);
        },
        true, {{0x001E87A0u, 64}, {0x001E89A0u, 64}});

    run("0018505c copy name pair", "0021", gen::unit_0021, 0x0018505Cu,
        {kPathA, kPathB, 0, 0}, setup_common,
        [](std::uint32_t a, std::uint32_t b, std::uint32_t, std::uint32_t) {
            return kd::vfs_copy_name_pair(a, b);
        },
        true, {{0x001E87A0u, 64}, {0x001E89A0u, 64}});

    // ---- tagged VFS wrappers ----
    run("00185088 change directory", "0021", gen::unit_0021, 0x00185088u,
        {kPathA, 0, 0, 0}, setup_common,
        [](std::uint32_t path, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_change_directory(path);
        },
        true, {{0x001E87A0u, 64}, {0x001E89A0u, 64}, {0x001FF7D4u, 4}});

    run("001850c4 make directory", "0021", gen::unit_0021, 0x001850C4u,
        {kPathB, 0, 0, 0}, setup_common,
        [](std::uint32_t path, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_make_directory(path);
        },
        true, {{0x001E87A0u, 64}, {0x001E89A0u, 64}, {0x001FF7D4u, 4}});

    run("00185100 store global 1ffbc0", "0021", gen::unit_0021, 0x00185100u,
        {0xCAFEBABEu, 0, 0, 0},
        []() { fill32(0x001FFBC0u, 4u, 0x11111111u); },
        [](std::uint32_t v, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::vfs_store_global_1ffbc0(v);
            return 0u;
        },
        false, {{0x001FFBC0u, 4}});

    run("00185110 create file 4arg", "0021", gen::unit_0021, 0x00185110u,
        {kPathA, 0x11112222u, 0x33334444u, 0}, setup_common,
        [](std::uint32_t path, std::uint32_t a2, std::uint32_t a3, std::uint32_t) {
            return kd::vfs_create_file(path, a2, a3);
        },
        true, {{0x001E87A0u, 64}, {0x001E89A0u, 64}, {0x001FF7D4u, 4}});

    run("0018516c create file p1 5arg", "0021", gen::unit_0021, 0x0018516Cu,
        {kPathA, 0x11112222u, 0x33334444u, 0x55556666u}, setup_common,
        [](std::uint32_t path, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4) {
            return kd::vfs_create_file_p1_4arg(path, a2, a3, a4);
        },
        true, {{0x001E87A0u, 64}, {0x001E89A0u, 64}, {0x001FF7D4u, 4}});

    run("001851d8 create file p1 6arg", "0021", gen::unit_0021, 0x001851D8u,
        {kPathA, 0x11112222u, 0x33334444u, 0x55556666u}, setup_common,
        [](std::uint32_t path, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
           std::uint32_t a5, std::uint32_t) {
            return kd::vfs_create_file_p1_5arg(path, a2, a3, a4, a5);
        },
        true, {{0x001E87A0u, 64}, {0x001E89A0u, 64}, {0x001FF7D4u, 4}},
        {0x77778888u, 0u});

    run("00185254 execute file", "0021", gen::unit_0021, 0x00185254u,
        {kPathB, 0, 0, 0}, setup_common,
        [](std::uint32_t path, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_execute_file(path);
        },
        true, {{0x001E87A0u, 64}, {0x001E89A0u, 64}, {0x001FF7D4u, 4}});

    run("00185290 call 00186498", "0021", gen::unit_0021, 0x00185290u,
        {kPathA, 0, 0, 0}, setup_common,
        [](std::uint32_t path, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_call_00186498(path);
        },
        true, {{0x001FF7D4u, 4}, {kObj, 8}});

    run("001852b8 delete file", "0021", gen::unit_0021, 0x001852B8u,
        {kPathB, 0, 0, 0}, setup_common,
        [](std::uint32_t path, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_delete_file(path);
        },
        true, {{0x001E87A0u, 64}, {0x001E89A0u, 64}, {0x001FF7D4u, 4}});

    run("001852f8 delete file wrapper", "0021", gen::unit_0021, 0x001852F8u,
        {kPathB, 0, 0, 0}, setup_common,
        [](std::uint32_t path, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_delete_file_void(path);
        },
        true, {{0x001E87A0u, 64}, {0x001E89A0u, 64}, {0x001FF7D4u, 4}});

    run("00185318 create symlink", "0021", gen::unit_0021, 0x00185318u,
        {kPathA, kPathB, 0, 0}, setup_common,
        [](std::uint32_t src, std::uint32_t dst, std::uint32_t, std::uint32_t) {
            return kd::vfs_create_symlink(src, dst);
        },
        true, {{kStackBuf, 64}, {0x001E87A0u, 64}, {0x001E89A0u, 64}});

    run("00185388 delete group", "0021", gen::unit_0021, 0x00185388u,
        {kLexeme, 0, 0, 0}, setup_common,
        [](std::uint32_t arg, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_delete_group(arg);
        },
        true, {{0x001E87A0u, 64}, {0x001E89A0u, 64}, {0x001FF7D4u, 8},
               {kObj, 8}});

    run("001853d8 get tweak ptr", "0021", gen::unit_0021, 0x001853D8u,
        {kPathA, 0, 0, 0}, setup_common,
        [](std::uint32_t arg, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_get_tweak_ptr(arg);
        },
        true, {{0x001E87A0u, 64}, {0x001E89A0u, 64}, {0x001FF7D4u, 4}});

    // ---- doubly-linked unlink (node offsets +4 prev, +8 next) ----
    auto setup_unlink_mid = []() {
        w32(0x00300000u + 4u, 0x00300100u);
        w32(0x00300000u + 8u, 0x00300200u);
        for (std::uint32_t i = 0; i < 6u; ++i) w32(0x00300000u + i * 4u, 0x10000000u + i);
        w32(0x00300000u + 4u, 0x00300100u);
        w32(0x00300000u + 8u, 0x00300200u);
        for (std::uint32_t i = 0; i < 6u; ++i) {
            w32(0x00300100u + i * 4u, 0x20000000u + i);
            w32(0x00300200u + i * 4u, 0x30000000u + i);
        }
    };
    run("00184d88 unlink middle", "0021", gen::unit_0021, 0x00184D88u,
        {0x00300000u, 0, 0, 0}, setup_unlink_mid,
        [](std::uint32_t node, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::vfs_dlist_unlink(node);
            return 0u;
        },
        false, {{0x00300000u, 24}, {0x00300100u, 24}, {0x00300200u, 24}});

    auto setup_unlink_head = []() {
        for (std::uint32_t i = 0; i < 6u; ++i) {
            w32(0x00300000u + i * 4u, 0x10000000u + i);
            w32(0x00300200u + i * 4u, 0x30000000u + i);
        }
        w32(0x00300000u + 4u, 0u);
        w32(0x00300000u + 8u, 0x00300200u);
    };
    run("00184d88 unlink head", "0021", gen::unit_0021, 0x00184D88u,
        {0x00300000u, 0, 0, 0}, setup_unlink_head,
        [](std::uint32_t node, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::vfs_dlist_unlink(node);
            return 0u;
        },
        false, {{0x00300000u, 24}, {0x00300200u, 24}});

    auto setup_unlink_tail = []() {
        for (std::uint32_t i = 0; i < 6u; ++i) {
            w32(0x00300000u + i * 4u, 0x10000000u + i);
            w32(0x00300100u + i * 4u, 0x20000000u + i);
        }
        w32(0x00300000u + 4u, 0x00300100u);
        w32(0x00300000u + 8u, 0u);
    };
    run("00184d88 unlink tail", "0021", gen::unit_0021, 0x00184D88u,
        {0x00300000u, 0, 0, 0}, setup_unlink_tail,
        [](std::uint32_t node, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::vfs_dlist_unlink(node);
            return 0u;
        },
        false, {{0x00300000u, 24}, {0x00300100u, 24}});

    auto setup_unlink_single = []() {
        for (std::uint32_t i = 0; i < 6u; ++i) w32(0x00300000u + i * 4u, 0x10000000u + i);
        w32(0x00300000u + 4u, 0u);
        w32(0x00300000u + 8u, 0u);
    };
    run("00184d88 unlink single", "0021", gen::unit_0021, 0x00184D88u,
        {0x00300000u, 0, 0, 0}, setup_unlink_single,
        [](std::uint32_t node, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::vfs_dlist_unlink(node);
            return 0u;
        },
        false, {{0x00300000u, 24}});

    // ---- Tweak.txt buffer init ----
    run("00184afc init tweak buffer", "0021", gen::unit_0021, 0x00184AFCu,
        {0, 0, 0, 0},
        []() {
            setup_fileio_strings();
            fill32(0x00300000u, 16u, 0xAAAAAAAAu);
            g_alloc_ptr = 0x00300000u;
        },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::vfs_init_tweak_txt_buffer();
            return 0u;
        },
        false, {{0x00300000u, 16}});

    g_alloc_ptr = 0u;
    run("00184afc init null allocation", "0021", gen::unit_0021, 0x00184AFCu,
        {0, 0, 0, 0},
        []() {
            setup_fileio_strings();
            fill32(0x00000000u, 4u, 0xFFFFFFFFu);
        },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::vfs_init_tweak_txt_buffer();
            return 0u;
        },
        false, {{0x00000000u, 4}});
    g_alloc_ptr = 0x00300000u;

    // ---- VFS pool/object initialization and tree-node helpers ----

    run("00184a34 init pools", "0021", gen::unit_0021, 0x00184A34u,
        {0, 0, 0, 0},
        []() {
            fill32(0x001FFB50u, 6u, 0xAAAAAAAAu);
            w32(0x001FFB64u, 0x00612345u);
        },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_init_pools();
        },
        true, {{0x001FFB50u, 24}});

    auto setup_vfs_core = []() {
        setup_fileio_strings();
        fill32(0x001FFB50u, 6u, 0xAAAAAAAAu);
        fill32(0x001FF7D4u, 4u, 0xBBBBBBBBu);
        fill32(0x001FFBC0u, 2u, 0xCCCCCCCCu);
        w32(0x001FFF34u, 0x00700000u);
        w32(0x001FFF90u, 0u);
        fill32(0x00800000u, 1u, 0xDDDDDDDDu);
        fill32(0x00800100u, 78u, 0xEEEEEEEEu);
    };
    run("00184b5c init core scale 0", "0021", gen::unit_0021, 0x00184B5Cu,
        {0, 0, 0, 0}, setup_vfs_core,
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_init_core();
        },
        true, {{0x001FFB50u, 24}, {0x001FF7D4u, 8}, {0x001FFBC0u, 4},
               {0x00800000u, 4}, {0x00800100u, 312}});

    run("00184b5c init core scale 1", "0021", gen::unit_0021, 0x00184B5Cu,
        {0, 0, 0, 0},
        []() {
            setup_fileio_strings();
            fill32(0x001FFB50u, 6u, 0xAAAAAAAAu);
            fill32(0x001FF7D4u, 4u, 0xBBBBBBBBu);
            fill32(0x001FFBC0u, 2u, 0xCCCCCCCCu);
            w32(0x001FFF34u, 0x00700000u);
            w32(0x001FFF90u, 1u);
            fill32(0x00800000u, 1u, 0xDDDDDDDDu);
            fill32(0x00800100u, 78u, 0xEEEEEEEEu);
        },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_init_core();
        },
        true, {{0x001FFB50u, 24}, {0x001FF7D4u, 8}, {0x001FFBC0u, 4},
               {0x00800000u, 4}, {0x00800100u, 312}});

    run("00184d2c node init group null", "0021", gen::unit_0021, 0x00184D2Cu,
        {0x00300000u, 2u, 0x1234u, 0},
        []() {
            w32(0x001FFBC0u, 0u);
            w32(0x001FFB58u, 0x0000B580u);
            fill32(0x00300000u, 6u, 0xAAAAAAAAu);
        },
        [](std::uint32_t node, std::uint32_t arg, std::uint32_t extra, std::uint32_t) {
            return kd::vfs_node_init(node, arg, extra);
        },
        true, {{0x00300000u, 24}});

    run("00184d2c node init group linked", "0021", gen::unit_0021, 0x00184D2Cu,
        {0x00300000u, 2u, 0x1234u, 0},
        []() {
            w32(0x001FFBC0u, 0x00310000u);
            w32(0x00310000u + 8u, 5u);
            w32(0x001FFB58u, 0x0000B580u);
            fill32(0x00300000u, 6u, 0xAAAAAAAAu);
            fill32(0x00310000u, 3u, 0x55555555u);
            w32(0x00310000u + 8u, 5u);
        },
        [](std::uint32_t node, std::uint32_t arg, std::uint32_t extra, std::uint32_t) {
            return kd::vfs_node_init(node, arg, extra);
        },
        true, {{0x00300000u, 24}, {0x00310000u, 12}});

    auto setup_pools = []() {
        w32(0x001FFB58u, 0x0001B580u);
        w32(0x001FFB5Cu, 0x0001B5C0u);
        w32(0x001FFB60u, 0x0001B600u);
    };

    for (std::uint32_t cls : {0xFFFFFFFEu, 8u, 16u, 40u}) {
        char name[64];
        std::snprintf(name, sizeof name, "00184dbc pool alloc class %u", cls);
        run(name, "0021", gen::unit_0021, 0x00184DBCu, {0x00300000u, cls, 0, 0},
            setup_pools,
            [](std::uint32_t node, std::uint32_t arg, std::uint32_t, std::uint32_t) {
                return kd::vfs_pool_alloc(node, arg);
            },
            true, {{0x001FFB58u, 12}});
    }

    for (std::uint32_t cls : {0xFFFFFFFEu, 8u, 16u, 40u}) {
        char name[64];
        std::snprintf(name, sizeof name, "00184e7c pool free class %u", cls);
        run(name, "0021", gen::unit_0021, 0x00184E7Cu, {0x00300000u, cls, 0, 0},
            setup_pools,
            [](std::uint32_t node, std::uint32_t arg, std::uint32_t, std::uint32_t) {
                return kd::vfs_pool_free(node, arg);
            },
            true, {{0x001FFB58u, 12}});
    }

    run("00184ee4 reset pool empty", "0021", gen::unit_0021, 0x00184EE4u,
        {0x00300000u, 2u, 0, 0},
        [&]() {
            setup_pools();
            fill32(0x00300000u, 6u, 0xAAAAAAAAu);
            w32(0x00300000u + 12u, 0u);
        },
        [](std::uint32_t node, std::uint32_t arg, std::uint32_t, std::uint32_t) {
            return kd::vfs_node_reset_pool(node, arg);
        },
        true, {{0x00300000u, 24}});

    run("00184ee4 reset pool replacing", "0021", gen::unit_0021, 0x00184EE4u,
        {0x00300000u, 8u, 0, 0},
        [&]() {
            setup_pools();
            fill32(0x00300000u, 6u, 0xAAAAAAAAu);
            w32(0x00300000u + 12u, 4u);
        },
        [](std::uint32_t node, std::uint32_t arg, std::uint32_t, std::uint32_t) {
            return kd::vfs_node_reset_pool(node, arg);
        },
        true, {{0x00300000u, 24}});

    constexpr std::uint32_t kFormatFrame = 0x00100000u - 1600u;
    run("00184f34 format paths", "0021", gen::unit_0021, 0x00184F34u,
        {kPathA, kPathB, 0, 0},
        []() {
            setup_fileio_strings();
            fill32(kFormatFrame, 400u, 0xAAAAAAAAu);
        },
        [](std::uint32_t a0, std::uint32_t a1, std::uint32_t, std::uint32_t) {
            return kd::vfs_format_paths(a0, a1);
        },
        true, {{kFormatFrame, 64}, {kFormatFrame + 512u, 64},
               {kFormatFrame + 1024u, 64}});

    // ---- string component copy (001863A0) ----
    run("001863a0 copy component before slash", "0021", gen::unit_0021,
        0x001863A0u, {0xDEADBEEFu, kDstBuf, kPathA, 0},
        []() {
            setup_fileio_strings();
            fill32(kDstBuf, 32u, 0xCCCCCCCCu);
        },
        [](std::uint32_t, std::uint32_t dst, std::uint32_t src, std::uint32_t) {
            return kd::vfs_copy_component(0u, dst, src);
        },
        true, {{kDstBuf, 32}, {kPathA, 16}});

    run("001863a0 copy component second path", "0021", gen::unit_0021,
        0x001863A0u, {0x12345678u, kDstBuf, kPathB, 0},
        []() {
            setup_fileio_strings();
            fill32(kDstBuf, 32u, 0xCCCCCCCCu);
        },
        [](std::uint32_t, std::uint32_t dst, std::uint32_t src, std::uint32_t) {
            return kd::vfs_copy_component(0u, dst, src);
        },
        true, {{kDstBuf, 32}, {kPathB, 16}});

    run("001863a0 copy component no slash", "0021", gen::unit_0021,
        0x001863A0u, {0xABCDEF01u, kDstBuf, kStrOmega, 0},
        []() {
            setup_fileio_strings();
            write_cstr(kStrOmega, "omega");
            fill32(kDstBuf, 32u, 0xCCCCCCCCu);
        },
        [](std::uint32_t, std::uint32_t dst, std::uint32_t src, std::uint32_t) {
            return kd::vfs_copy_component(0u, dst, src);
        },
        true, {{kDstBuf, 32}, {kStrOmega, 16}});

    run("001863a0 copy component leading slash", "0021", gen::unit_0021,
        0x001863A0u, {0x87654321u, kDstBuf, 0x001FF118u, 0},
        []() {
            setup_fileio_strings();
            fill32(kDstBuf, 32u, 0xCCCCCCCCu);
        },
        [](std::uint32_t, std::uint32_t dst, std::uint32_t src, std::uint32_t) {
            return kd::vfs_copy_component(0u, dst, src);
        },
        true, {{kDstBuf, 32}});

    // ---- linked-list append (0018674C) ----
    run("0018674c append to empty list", "0021", gen::unit_0021,
        0x0018674Cu, {kListHead, kListNode3, 0, 0},
        []() {
            w32(kListHead, 0u);
            fill32(kListNode3, 6u, 0xAAAAAAAAu);
        },
        [](std::uint32_t head, std::uint32_t node, std::uint32_t, std::uint32_t) {
            return kd::vfs_list_append_node(head, node);
        },
        true, {{kListHead, 4}, {kListNode3, 24}});

    run("0018674c append to existing list", "0021", gen::unit_0021,
        0x0018674Cu, {kListHead, kListNode3, 0, 0},
        []() {
            w32(kListHead, kListNode1);
            fill32(kListNode1, 6u, 0x11111111u);
            fill32(kListNode2, 6u, 0x22222222u);
            fill32(kListNode3, 6u, 0xBBBBBBBBu);
            w32(kListNode1 + 4u, kListNode2);
            w32(kListNode2 + 4u, 0u);
            w32(kListNode1 + 8u, 0u);
            w32(kListNode2 + 8u, kListNode1);
        },
        [](std::uint32_t head, std::uint32_t node, std::uint32_t, std::uint32_t) {
            return kd::vfs_list_append_node(head, node);
        },
        true, {{kListHead, 4}, {kListNode1, 24}, {kListNode2, 24},
               {kListNode3, 24}});

    // ---- list name lookup via strcmp boundary (001868D8) ----
    auto setup_name_list = []() {
        setup_fileio_strings();
        write_cstr(kStrAlpha, "alpha");
        write_cstr(kStrBeta, "beta");
        write_cstr(kStrGamma, "gamma");
        write_cstr(kStrOmega, "omega");
        w32(kListHead, kListNode1);
        fill32(kListNode1, 6u, 0x11111111u);
        fill32(kListNode2, 6u, 0x22222222u);
        w32(kListNode1 + 4u, kListNode2);
        w32(kListNode1 + 12u, kStrAlpha);
        w32(kListNode2 + 4u, 0u);
        w32(kListNode2 + 12u, kStrBeta);
    };

    run("001868d8 find first name", "0021", gen::unit_0021, 0x001868D8u,
        {kListHead, kStrAlpha, 0, 0}, setup_name_list,
        [](std::uint32_t head, std::uint32_t key, std::uint32_t, std::uint32_t) {
            return kd::vfs_list_find_by_name(head, key);
        },
        true, {{kListHead, 4}, {kListNode1, 24}, {kListNode2, 24}});

    run("001868d8 find second name", "0021", gen::unit_0021, 0x001868D8u,
        {kListHead, kStrBeta, 0, 0}, setup_name_list,
        [](std::uint32_t head, std::uint32_t key, std::uint32_t, std::uint32_t) {
            return kd::vfs_list_find_by_name(head, key);
        },
        true, {{kListHead, 4}, {kListNode1, 24}, {kListNode2, 24}});

    run("001868d8 name not found", "0021", gen::unit_0021, 0x001868D8u,
        {kListHead, kStrOmega, 0, 0}, setup_name_list,
        [](std::uint32_t head, std::uint32_t key, std::uint32_t, std::uint32_t) {
            return kd::vfs_list_find_by_name(head, key);
        },
        true, {{kListHead, 4}, {kListNode1, 24}, {kListNode2, 24}});

    run("001868d8 empty name list", "0021", gen::unit_0021, 0x001868D8u,
        {kListHead, kStrAlpha, 0, 0},
        [&]() {
            setup_name_list();
            w32(kListHead, 0u);
        },
        [](std::uint32_t head, std::uint32_t key, std::uint32_t, std::uint32_t) {
            return kd::vfs_list_find_by_name(head, key);
        },
        true, {{kListHead, 4}});

    // ---- list metadata-key lookup (00186930) ----
    auto setup_meta_list = []() {
        w32(kListHead, kListNode1);
        fill32(kListNode1, 6u, 0x11111111u);
        fill32(kListNode2, 6u, 0x22222222u);
        fill32(kMeta1, 8u, 0x33333333u);
        fill32(kMeta2, 8u, 0x44444444u);
        w32(kListNode1 + 4u, kListNode2);
        w32(kListNode1 + 16u, kMeta1);
        w32(kListNode2 + 4u, 0u);
        w32(kListNode2 + 16u, kMeta2);
        w32(kMeta1 + 8u, 0x1111u);
        w32(kMeta1 + 12u, 0x2222u);
        w32(kMeta1 + 16u, 0x3333u);
        w32(kMeta2 + 8u, 0x4444u);
        w32(kMeta2 + 12u, 0x5555u);
        w32(kMeta2 + 16u, 0x6666u);
    };

    run("00186930 meta key index 1 first", "0021", gen::unit_0021,
        0x00186930u, {kListHead, 1u, 0x2222u, 0}, setup_meta_list,
        [](std::uint32_t head, std::uint32_t index, std::uint32_t key,
           std::uint32_t) {
            return kd::vfs_list_find_meta(head, index, key);
        },
        true, {{kListHead, 4}, {kListNode1, 24}, {kListNode2, 24},
               {kMeta1, 32}, {kMeta2, 32}});

    run("00186930 meta key index 1 second", "0021", gen::unit_0021,
        0x00186930u, {kListHead, 1u, 0x5555u, 0}, setup_meta_list,
        [](std::uint32_t head, std::uint32_t index, std::uint32_t key,
           std::uint32_t) {
            return kd::vfs_list_find_meta(head, index, key);
        },
        true, {{kListHead, 4}, {kListNode1, 24}, {kListNode2, 24},
               {kMeta1, 32}, {kMeta2, 32}});

    run("00186930 meta key index 2", "0021", gen::unit_0021,
        0x00186930u, {kListHead, 2u, 0x6666u, 0}, setup_meta_list,
        [](std::uint32_t head, std::uint32_t index, std::uint32_t key,
           std::uint32_t) {
            return kd::vfs_list_find_meta(head, index, key);
        },
        true, {{kListHead, 4}, {kListNode1, 24}, {kListNode2, 24},
               {kMeta1, 32}, {kMeta2, 32}});

    run("00186930 meta key missing", "0021", gen::unit_0021,
        0x00186930u, {kListHead, 0u, 0x7777u, 0}, setup_meta_list,
        [](std::uint32_t head, std::uint32_t index, std::uint32_t key,
           std::uint32_t) {
            return kd::vfs_list_find_meta(head, index, key);
        },
        true, {{kListHead, 4}, {kListNode1, 24}, {kListNode2, 24},
               {kMeta1, 32}, {kMeta2, 32}});

    run("00186930 meta key empty list", "0021", gen::unit_0021,
        0x00186930u, {kListHead, 0u, 0x1111u, 0},
        [&]() {
            setup_meta_list();
            w32(kListHead, 0u);
        },
        [](std::uint32_t head, std::uint32_t index, std::uint32_t key,
           std::uint32_t) {
            return kd::vfs_list_find_meta(head, index, key);
        },
        true, {{kListHead, 4}});

    // ---- list membership (00186968) ----
    run("00186968 contains first", "0021", gen::unit_0021, 0x00186968u,
        {kListHead, kListNode1, 0, 0}, setup_meta_list,
        [](std::uint32_t head, std::uint32_t target, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_list_contains(head, target);
        },
        true, {{kListHead, 4}, {kListNode1, 24}, {kListNode2, 24}});

    run("00186968 contains second", "0021", gen::unit_0021, 0x00186968u,
        {kListHead, kListNode2, 0, 0}, setup_meta_list,
        [](std::uint32_t head, std::uint32_t target, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_list_contains(head, target);
        },
        true, {{kListHead, 4}, {kListNode1, 24}, {kListNode2, 24}});

    run("00186968 missing node", "0021", gen::unit_0021, 0x00186968u,
        {kListHead, kListNode3, 0, 0}, setup_meta_list,
        [](std::uint32_t head, std::uint32_t target, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_list_contains(head, target);
        },
        true, {{kListHead, 4}, {kListNode1, 24}, {kListNode2, 24}});

    run("00186968 empty list", "0021", gen::unit_0021, 0x00186968u,
        {kListHead, kListNode1, 0, 0},
        [&]() {
            setup_meta_list();
            w32(kListHead, 0u);
        },
        [](std::uint32_t head, std::uint32_t target, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_list_contains(head, target);
        },
        true, {{kListHead, 4}});

    // ---- node-init wrappers (00185A70 / 00185A9C) ----
    auto setup_keep_node = [&]() {
        setup_pools();
        w32(0x001FFBC0u, 0u);
        fill32(0x00300000u, 6u, 0xAAAAAAAAu);
    };
    run("00185a70 node init keep", "0021", gen::unit_0021, 0x00185A70u,
        {0x00300000u, 8u, 0u, 0u}, setup_keep_node,
        [](std::uint32_t node, std::uint32_t arg, std::uint32_t,
           std::uint32_t) { return kd::vfs_node_init_keep(node, arg); },
        true, {{0x00300000u, 24}});
    run("00185a9c node init keep extra", "0021", gen::unit_0021, 0x00185A9Cu,
        {0x00300000u, 16u, 0x1234u, 0u}, setup_keep_node,
        [](std::uint32_t node, std::uint32_t arg, std::uint32_t extra,
           std::uint32_t) {
            return kd::vfs_node_init_keep_extra(node, arg, extra);
        },
        true, {{0x00300000u, 24}});

    // ---- tree root/current fields (00185C2C / 00185C54) ----
    auto setup_tree_obj = [&]() {
        fill32(kObj, 4u, 0u);
        w32(kObj + 0u, kListHead);
        w32(kObj + 4u, kListNode2);
        w32(kObj + 8u, kListNode1);
        w32(kListHead, kListNode1);
        w32(kListNode1 + 4u, 0u);
    };
    run("00185c54 install root target present", "0021", gen::unit_0021,
        0x00185C54u, {kObj, kListHead, 0, 0}, setup_tree_obj,
        [](std::uint32_t obj, std::uint32_t node, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_set_root(obj, node); },
        true, {{kObj, 16}, {kListHead, 8}, {kListNode1, 16}});
    run("00185c54 install root target absent", "0021", gen::unit_0021,
        0x00185C54u, {kObj, kListHead, 0, 0},
        [&]() {
            setup_tree_obj();
            w32(kListHead, 0u);
        },
        [](std::uint32_t obj, std::uint32_t node, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_set_root(obj, node); },
        true, {{kObj, 16}, {kListHead, 8}});
    run("00185c54 set root when field4 empty", "0021", gen::unit_0021,
        0x00185C54u, {kObj, kListHead, 0, 0},
        [&]() {
            setup_tree_obj();
            w32(kObj + 4u, 0u);
        },
        [](std::uint32_t obj, std::uint32_t node, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_set_root(obj, node); },
        true, {{kObj, 16}, {kListHead, 8}});
    run("00185c2c set alternate existing root", "0021", gen::unit_0021,
        0x00185C2Cu, {kObj, kListNode3, 0, 0}, setup_tree_obj,
        [](std::uint32_t obj, std::uint32_t node, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_set_alternate(obj, node); },
        true, {{kObj, 16}});
    run("00185c2c set alternate empty root", "0021", gen::unit_0021,
        0x00185C2Cu, {kObj, kListHead, 0, 0},
        [&]() {
            setup_tree_obj();
            w32(kObj + 0u, 0u);
        },
        [](std::uint32_t obj, std::uint32_t node, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_set_alternate(obj, node); },
        true, {{kObj, 16}, {kListHead, 8}});

    // ---- name resolution into root (00186348) ----
    auto setup_named_tree = [&]() {
        setup_fileio_strings();
        write_cstr(kStrAlpha, "levels");
        write_cstr(kStrBeta, "alpha");
        w32(kListHead, kListNode1);
        fill32(kListNode1, 8u, 0u);
        w32(kListNode1 + 4u, 0u);
        w32(kListNode1 + 12u, kStrAlpha);
        w32(kListNode1 + 16u, kMeta1);
        fill32(kMeta1, 8u, 0u);
        w32(kMeta1 + 8u, kListHead2);
        w32(kListHead2, kListNode2);
        fill32(kListNode2, 8u, 0u);
        w32(kListNode2 + 4u, 0u);
        w32(kListNode2 + 12u, kStrBeta);
        w32(kListNode2 + 16u, kMeta2);
        fill32(kMeta2, 8u, 0u);
        fill32(kObj, 4u, 0u);
        w32(kObj + 0u, kListHead);
        w32(kObj + 4u, kListHead2);
    };
    run("00186348 enter found name", "0021", gen::unit_0021, 0x00186348u,
        {kObj, kStrAlpha, 0, 0}, setup_named_tree,
        [](std::uint32_t obj, std::uint32_t name, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_enter_name(obj, name); },
        true, {{kObj, 16}, {kListHead2, 8}});
    run("00186348 enter missing name", "0021", gen::unit_0021, 0x00186348u,
        {kObj, kStrOmega, 0, 0}, setup_named_tree,
        [](std::uint32_t obj, std::uint32_t name, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_enter_name(obj, name); },
        true, {{kObj, 16}, {kListHead2, 8}});

    // ---- path traversal (001862F4 / 001863E0 / 00186498) ----
    constexpr std::uint32_t kPathFrame862f4 = 0x00100000u - 16u - 592u;
    run("001862f4 walk single component", "0021", gen::unit_0021, 0x001862F4u,
        {kObj, kStrAlpha, 0, 0}, setup_named_tree,
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t,
           std::uint32_t) { return kd::vfs_path_call_001862f4(obj, path); },
        true, {{kObj, 16}, {kPathFrame862f4, 16}});
    run("001862f4 walk two components", "0021", gen::unit_0021, 0x001862F4u,
        {kObj, kPathA, 0, 0},
        [&]() {
            setup_named_tree();
            write_cstr(kPathA, "levels/alpha");
        },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t,
           std::uint32_t) { return kd::vfs_path_call_001862f4(obj, path); },
        true, {{kObj, 16}, {kListHead, 8}, {kListHead2, 8},
               {kPathFrame862f4, 16}});
    run("001863e0 leading slash", "0021", gen::unit_0021, 0x001863E0u,
        {kObj, 0x001FF118u, 1u, 0u}, setup_named_tree,
        [](std::uint32_t obj, std::uint32_t str, std::uint32_t flag,
           std::uint32_t) {
            return kd::vfs_path_walk_001863e0(obj, str, flag);
        },
        true, {{kObj, 16}});
    run("001863e0 flag zero no slash", "0021", gen::unit_0021, 0x001863E0u,
        {kObj, kStrAlpha, 0u, 0u}, setup_named_tree,
        [](std::uint32_t obj, std::uint32_t str, std::uint32_t flag,
           std::uint32_t) {
            return kd::vfs_path_walk_001863e0(obj, str, flag);
        },
        true, {{kObj, 16}, {0x00100000u - 592u, 16}});
    run("001863e0 parse zero returns early", "0021", gen::unit_0021,
        0x001863E0u, {kObj, kStrZero, 1u, 0u},
        [&]() {
            setup_named_tree();
            write_cstr(kStrZero, "zero");
        },
        [](std::uint32_t obj, std::uint32_t str, std::uint32_t flag,
           std::uint32_t) {
            return kd::vfs_path_walk_001863e0(obj, str, flag);
        },
        true, {{kObj, 16}, {0x00100000u - 592u, 16}});

    run("00186498 lookup two components", "0021", gen::unit_0021,
        0x00186498u, {kObj, kPathA, kListHead, 0},
        [&]() {
            setup_named_tree();
            write_cstr(kPathA, "levels/alpha");
        },
        [](std::uint32_t obj, std::uint32_t str, std::uint32_t field,
           std::uint32_t) {
            return kd::vfs_path_lookup_00186498(obj, str, field);
        },
        true, {{kObj, 16}, {kListHead, 8}, {kListHead2, 8},
               {0x00100000u - 592u, 16}});
    run("00186498 lookup leading slash", "0021", gen::unit_0021,
        0x00186498u, {kObj, 0x001FF118u, kListHead, 0},
        [&]() {
            setup_named_tree();
            w32(kObj + 4u, kListHead);
        },
        [](std::uint32_t obj, std::uint32_t str, std::uint32_t field,
           std::uint32_t) {
            return kd::vfs_path_lookup_00186498(obj, str, field);
        },
        true, {{kObj, 16}});
    run("00186498 lookup missing name", "0021", gen::unit_0021,
        0x00186498u, {kObj, kPathA, kListHead, 0},
        [&]() {
            setup_named_tree();
            write_cstr(kPathA, "levels/missing");
        },
        [](std::uint32_t obj, std::uint32_t str, std::uint32_t field,
           std::uint32_t) {
            return kd::vfs_path_lookup_00186498(obj, str, field);
        },
        true, {{kListHead, 8}, {kListHead2, 8}, {0x00100000u - 592u, 16}});
    run("00186498 lookup parse zero", "0021", gen::unit_0021,
        0x00186498u, {kObj, kStrZero, kListHead, 0},
        [&]() {
            setup_named_tree();
            write_cstr(kStrZero, "zero");
        },
        [](std::uint32_t obj, std::uint32_t str, std::uint32_t field,
           std::uint32_t) {
            return kd::vfs_path_lookup_00186498(obj, str, field);
        },
        true, {{kListHead, 8}, {0x00100000u - 592u, 16}});

    // ---- VFS tree/lifecycle methods (new batch) ----
    auto setup_group_keep = []() {
        w32(kListHead, kListNode1);
        fill32(kListNode1, 6u, 0u);
        w32(kListNode1 + 0u, 0x1234u);
        w32(kListNode1 + 16u, kMeta1);
        fill32(kMeta1, 8u, 0u);
    };
    run("00185414 delete group keeps nonmatching", "0021", gen::unit_0021,
        0x00185414u, {kListHead, 0x9999u, 0, 0}, setup_group_keep,
        [](std::uint32_t list_slot, std::uint32_t group, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_group_delete(list_slot, group, 0u);
        },
        true, {{kListHead, 4}, {kListNode1, 24}, {kMeta1, 16}});

    constexpr std::uint32_t kGroupPtr = 0x00340000u;
    auto setup_group_remove = [&]() {
        fill32(kGroupPtr, 4u, 0u);
        w32(kGroupPtr + 8u, 5u);
        w32(kListHead, kListNode1);
        fill32(kListNode1, 6u, 0u);
        w32(kListNode1 + 0u, kGroupPtr);
        w32(kListNode1 + 16u, kMeta1);
        fill32(kMeta1, 8u, 0u);
        ps2::st16(kMeta1, 3u);
        ps2::st16(kMeta1 + 2u, 1u);
    };
    run("00185414 delete group removes match", "0021", gen::unit_0021,
        0x00185414u, {kListHead, kGroupPtr, 0, 0}, setup_group_remove,
        [](std::uint32_t list_slot, std::uint32_t group, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_group_delete(list_slot, group, 0u);
        },
        true, {{kListHead, 4}, {kListNode1, 24}, {kMeta1, 16},
               {kGroupPtr, 12}});

    run("00185414 delete group recurses into child", "0021", gen::unit_0021,
        0x00185414u, {kListHead, kGroupPtr, 0, 0},
        [&]() {
            setup_group_remove();
            // Convert node1 into a non-leaf directory (flag 0) with a child list.
            ps2::st16(kMeta1 + 2u, 0u);
            w32(kMeta1 + 8u, kListHead2);
            w32(kListHead2, kListNode2);
            fill32(kListNode2, 6u, 0u);
            w32(kListNode2 + 0u, kGroupPtr);
            w32(kListNode2 + 16u, kMeta2);
            fill32(kMeta2, 8u, 0u);
            ps2::st16(kMeta2, 3u);
            ps2::st16(kMeta2 + 2u, 1u);
        },
        [](std::uint32_t list_slot, std::uint32_t group, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_group_delete(list_slot, group, 0u);
        },
        true, {{kListHead, 4}, {kListHead2, 4}, {kListNode1, 24},
               {kListNode2, 24}, {kMeta1, 16}, {kMeta2, 16},
               {kGroupPtr, 12}});

    // ---- node release (001854D0) ----
    auto setup_release_base = [](std::uint16_t tag, std::uint16_t flag,
                                 std::uint32_t child) {
        fill32(0x00300000u, 6u, 0u);
        w32(0x00300000u + 4u, 0u);
        ps2::st16(0x00300000u, tag);
        ps2::st16(0x00300000u + 2u, flag);
        w32(0x00300000u + 8u, child);
    };
    run("001854d0 release count above zero", "0021", gen::unit_0021,
        0x001854D0u, {0x00300000u, 0, 0, 0},
        []() {
            fill32(0x00300000u, 6u, 0u);
            w32(0x00300000u + 4u, 2u);
        },
        [](std::uint32_t node, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_node_release(node);
        },
        true, {{0x00300000u, 24}});

    run("001854d0 release underflow unknown tag", "0021", gen::unit_0021,
        0x001854D0u, {0x00300000u, 0, 0, 0},
        [&]() { setup_release_base(0u, 0u, 0x00350000u); },
        [](std::uint32_t node, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_node_release(node);
        },
        true, {{0x00300000u, 24}, {0x00350000u, 8}});

    run("001854d0 release tag4 frees child", "0021", gen::unit_0021,
        0x001854D0u, {0x00300000u, 0, 0, 0},
        [&]() {
            setup_release_base(4u, 0u, 0x00350000u);
            fill32(0x00350000u, 2u, 0xAAAAAAAAu);
        },
        [](std::uint32_t node, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_node_release(node);
        },
        true, {{0x00300000u, 24}, {0x00350000u, 8}});

    run("001854d0 release tag3 flag skips child", "0021", gen::unit_0021,
        0x001854D0u, {0x00300000u, 0, 0, 0},
        [&]() { setup_release_base(3u, 1u, 0x00350000u); },
        [](std::uint32_t node, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_node_release(node);
        },
        true, {{0x00300000u, 24}, {0x00350000u, 8}});

    run("001854d0 release tag3 no child", "0021", gen::unit_0021,
        0x001854D0u, {0x00300000u, 0, 0, 0},
        [&]() { setup_release_base(3u, 0u, 0u); },
        [](std::uint32_t node, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_node_release(node);
        },
        true, {{0x00300000u, 24}});

    run("001854d0 release tag3 child empty list", "0021", gen::unit_0021,
        0x001854D0u, {0x00300000u, 0, 0, 0},
        [&]() {
            setup_release_base(3u, 0u, 0x00350000u);
            w32(0x00350000u, 0u);
        },
        [](std::uint32_t node, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_node_release(node);
        },
        true, {{0x00300000u, 24}, {0x00350000u, 8}});

    run("001854d0 release tag3 clears and frees child list", "0021",
        gen::unit_0021, 0x001854D0u, {0x00300000u, 0, 0, 0},
        [&]() {
            setup_release_base(3u, 0u, 0x00350000u);
            w32(0x00350000u, 0x00350100u);
            fill32(0x00350100u, 6u, 0u);
            w32(0x00350100u + 16u, 0x00350200u);
            fill32(0x00350200u, 8u, 0u);
            w32(0x00350200u + 4u, 1u);
        },
        [](std::uint32_t node, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_node_release(node);
        },
        true, {{0x00300000u, 24}, {0x00350000u, 8}, {0x00350100u, 24},
               {0x00350200u, 16}});

    // ---- enter .PROCESS (00185578) ----
    auto setup_process_tree = [&]() {
        setup_fileio_strings();
        w32(kListHead, kListNode1);
        fill32(kListNode1, 8u, 0u);
        w32(kListNode1 + 12u, 0x001FF888u);
        w32(kListNode1 + 16u, kMeta1);
        fill32(kMeta1, 8u, 0u);
        ps2::st16(kMeta1, 3u);
        w32(kMeta1 + 8u, kListHead2);
        fill32(kListHead2, 8u, 0u);
        w32(kListHead2, kListNode2);
        fill32(kListNode2, 8u, 0u);
        fill32(kObj, 4u, 0u);
        w32(kObj + 0u, kListHead);
        w32(kObj + 4u, kListHead);
    };
    run("00185578 enter process found", "0021", gen::unit_0021,
        0x00185578u, {kObj, 0, 0, 0}, setup_process_tree,
        [](std::uint32_t obj, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_tree_enter_process(obj);
        },
        true, {{kObj, 16}, {kListHead, 8}, {kListHead2, 8}});

    run("00185578 enter process missing", "0021", gen::unit_0021,
        0x00185578u, {kObj, 0, 0, 0},
        [&]() {
            setup_process_tree();
            w32(kListHead, 0u);
        },
        [](std::uint32_t obj, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_tree_enter_process(obj);
        },
        true, {{kObj, 16}, {kListHead, 8}});

    run("00185578 enter process non-dir meta", "0021", gen::unit_0021,
        0x00185578u, {kObj, 0, 0, 0},
        [&]() {
            setup_process_tree();
            ps2::st16(kMeta1, 0u);
        },
        [](std::uint32_t obj, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_tree_enter_process(obj);
        },
        true, {{kObj, 16}, {kListHead, 8}});

    // ---- path format helpers (001869EC) used by tree refresh ----
    constexpr std::uint32_t kFmtFrame = 0x00100000u - 592u;
    run("001869ec format full no parent", "0021", gen::unit_0021,
        0x001869ECu, {kListHead, kDstBuf, kStrAlpha, 0},
        [&]() {
            setup_fileio_strings();
            write_cstr(kStrAlpha, "levels");
            w32(kListHead, kListNode1);
            fill32(kListNode1, 8u, 0u);
            w32(kListNode1 + 12u, kStrAlpha);
            fill32(kDstBuf, 32u, 0xAAAAAAAAu);
        },
        [](std::uint32_t obj, std::uint32_t out, std::uint32_t initial,
           std::uint32_t) {
            return kd::vfs_path_format_full(obj, out, initial);
        },
        true, {{kDstBuf, 32}, {kFmtFrame, 32}});

    run("001869ec format full parent chain", "0021", gen::unit_0021,
        0x001869ECu, {0x00371000u, kDstBuf, kStrAlpha, 0},
        [&]() {
            setup_fileio_strings();
            write_cstr(kStrAlpha, "levels");
            write_cstr(kStrBeta, "child");
            constexpr std::uint32_t kChildHead = 0x00371000u;
            constexpr std::uint32_t kParentHead = 0x00371010u;
            w32(kChildHead, kListNode1);
            fill32(kListNode1, 8u, 0u);
            w32(kListNode1 + 4u, kListNode2);
            w32(kListNode1 + 12u, kStrAlpha);
            fill32(kListNode2, 8u, 0u);
            w32(kListNode2 + 12u, 0x001FF120u);
            w32(kListNode2 + 16u, kMeta2);
            fill32(kMeta2, 8u, 0u);
            w32(kMeta2 + 8u, kParentHead);
            w32(kParentHead, kListNode3);
            fill32(kListNode3, 8u, 0u);
            w32(kListNode3 + 12u, kStrBeta);
            w32(kListNode3 + 16u, kMeta1);
            fill32(kMeta1, 8u, 0u);
            w32(kMeta1 + 8u, kChildHead);
            fill32(kDstBuf, 32u, 0xAAAAAAAAu);
        },
        [](std::uint32_t obj, std::uint32_t out, std::uint32_t initial,
           std::uint32_t) {
            return kd::vfs_path_format_full(obj, out, initial);
        },
        true, {{kDstBuf, 32}, {kFmtFrame, 64}});

    // ---- tree refresh (0018563C) ----
    constexpr std::uint32_t kRefreshFrame = 0x00100000u - 624u;
    run("0018563c refresh inactive", "0021", gen::unit_0021, 0x0018563Cu,
        {kObj, 0x001FF118u, 0, 0},
        [&]() {
            fill32(kObj, 4u, 0u);
            w32(kObj + 12u, 0u);
        },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t initial,
           std::uint32_t) { return kd::vfs_tree_refresh(obj, path, initial); },
        true, {{kObj, 16}});

    run("0018563c refresh clears and returns old when root null", "0021",
        gen::unit_0021, 0x0018563Cu, {kObj, 0x001FF118u, 0, 0},
        [&]() {
            fill32(kObj, 4u, 0u);
            w32(kObj + 12u, 0x55u);
        },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t initial,
           std::uint32_t) { return kd::vfs_tree_refresh(obj, path, initial); },
        true, {{kObj, 16}});

    run("0018563c refresh tag4 callback", "0021", gen::unit_0021,
        0x0018563Cu, {kObj, 0x001FF118u, kStrAlpha, 0},
        [&]() {
            setup_fileio_strings();
            write_cstr(kStrAlpha, "dir");
            fill32(kObj, 4u, 0u);
            w32(kObj + 0u, kListHead);
            w32(kObj + 4u, kListHead);
            w32(kObj + 8u, 0u);
            w32(kObj + 12u, 1u);
            w32(kListHead, kListNode1);
            fill32(kListNode1, 8u, 0u);
            w32(kListNode1 + 12u, kStrAlpha);
            w32(kListNode1 + 16u, kMeta1);
            fill32(kMeta1, 8u, 0u);
            ps2::st16(kMeta1, 4u);
            w32(kMeta1 + 8u, 0x00350000u);
            fill32(0x00350000u, 32u, 0u);
            w32(0x00350000u + 20u, 0x00351000u);
            fill32(0x00351000u, 16u, 0u);
            ps2::st16(0x00351000u + 8u, 0x24u);
            w32(0x00351000u + 12u, 0x00191000u);
            fill32(kRefreshFrame, 64u, 0xAAAAAAAAu);
        },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t initial,
           std::uint32_t) { return kd::vfs_tree_refresh(obj, path, initial); },
        true, {{kObj, 16}, {kListHead, 8}, {kListNode1, 24}, {kMeta1, 16},
               {kRefreshFrame, 32}});

    run("0018563c refresh caps sibling scan at 128", "0021", gen::unit_0021,
        0x0018563Cu, {kObj, 0x001FF118u, kStrAlpha, 0},
        [&]() {
            setup_fileio_strings();
            write_cstr(kStrAlpha, "dir");
            fill32(kObj, 4u, 0u);
            w32(kObj + 0u, kListHead);
            w32(kObj + 4u, kListHead);
            w32(kObj + 8u, 0u);
            w32(kObj + 12u, 1u);
            constexpr std::uint32_t kSibBase = 0x00380000u;
            w32(kListHead, kSibBase);
            fill32(kMeta1, 16u, 0u);
            ps2::st16(kMeta1, 0u);
            for (std::uint32_t i = 0; i < 130u; ++i) {
                const std::uint32_t node = kSibBase + i * 32u;
                w32(node + 0u, 0u);
                w32(node + 4u, i + 1u < 130u ? node + 32u : 0u);
                w32(node + 8u, 0u);
                w32(node + 12u, kStrAlpha);
                w32(node + 16u, kMeta1);
            }
        },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t initial,
           std::uint32_t) { return kd::vfs_tree_refresh(obj, path, initial); },
        true, {{kObj, 16}, {kListHead, 8}});

    // ---- tree tweak lookup/reset (00185780 / 00185730) ----
    auto setup_tweak_tree = [&](std::uint16_t tag) {
        setup_fileio_strings();
        write_cstr(kStrAlpha, "levels");
        w32(kListHead, kListNode1);
        fill32(kListNode1, 8u, 0u);
        w32(kListNode1 + 12u, kStrAlpha);
        w32(kListNode1 + 16u, kMeta1);
        fill32(kMeta1, 16u, 0u);
        ps2::st16(kMeta1, tag);
        w32(kMeta1 + 8u, 0xCAFE1234u);
        fill32(kObj, 4u, 0u);
        w32(kObj + 0u, kListHead);
        w32(kObj + 4u, kListHead);
    };
    run("00185780 tweak entry tag4", "0021", gen::unit_0021, 0x00185780u,
        {kObj, kStrAlpha, 0, 0}, [&]() { setup_tweak_tree(4u); },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_get_tweak_entry(obj, path); },
        true, {{kObj, 16}, {kListHead, 8}, {kListNode1, 24}, {kMeta1, 16}});

    run("00185780 tweak entry non-tag4", "0021", gen::unit_0021, 0x00185780u,
        {kObj, kStrAlpha, 0, 0}, [&]() { setup_tweak_tree(0u); },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_get_tweak_entry(obj, path); },
        true, {{kObj, 16}, {kListHead, 8}});

    run("00185780 tweak entry missing", "0021", gen::unit_0021, 0x00185780u,
        {kObj, kStrAlpha, 0, 0},
        [&]() {
            setup_tweak_tree(4u);
            w32(kListHead, 0u);
        },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_get_tweak_entry(obj, path); },
        true, {{kObj, 16}, {kListHead, 8}});

    run("00185730 reset clears flag", "0021", gen::unit_0021, 0x00185730u,
        {kObj, 0, 0, 0},
        [&]() {
            fill32(kObj, 4u, 0u);
            w32(kObj + 12u, 0x77u);
        },
        [](std::uint32_t obj, std::uint32_t, std::uint32_t initial,
           std::uint32_t) {
            return kd::vfs_tree_reset_00185730(obj, initial);
        },
        true, {{kObj, 16}});

    run("00185730 reset zero flag no-op", "0021", gen::unit_0021, 0x00185730u,
        {kObj, 0, 0x1234u, 0},
        [&]() {
            fill32(kObj, 4u, 0u);
            w32(kObj + 12u, 0u);
        },
        [](std::uint32_t obj, std::uint32_t, std::uint32_t initial,
           std::uint32_t) {
            return kd::vfs_tree_reset_00185730(obj, initial);
        },
        true, {{kObj, 16}});

    // ---- node init with metadata (00185AC4) ----
    constexpr std::uint32_t kMetaAlloc = 0x00480100u;
    constexpr std::uint32_t kNodeAlloc = 0x00480200u;
    auto setup_meta_init = []() {
        w32(0x001FFB50u, 0x100u);
        w32(0x001FFB54u, 0x200u);
        w32(0x001FFB64u, 0x00700000u);
        w32(0x001FFBC0u, 0u);
        fill32(kMetaAlloc, 32u, 0xAAAAAAAAu);
        fill32(kNodeAlloc, 24u, 0xBBBBBBBBu);
    };
    run("00185ac4 node init with meta", "0021", gen::unit_0021, 0x00185AC4u,
        {kNodeAlloc, kStrAlpha, 0x11111111u, 0x22222222u},
        setup_meta_init,
        [](std::uint32_t node, std::uint32_t arg, std::uint32_t a2,
           std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
           std::uint32_t flags) {
            return kd::vfs_node_init_with_meta(node, arg, a2, a3, a4, a5,
                                               flags);
        },
        true, {{kMetaAlloc, 32}, {kNodeAlloc, 24}},
        {0x33333333u, 0x44444444u, 0x00001234u});

    // ---- remaining VFS tree/lifecycle methods ----
    auto setup_lifecycle_pools = []() {
        w32(0x001FFB50u, 0x100u);
        w32(0x001FFB54u, 0x200u);
        w32(0x001FFB58u, 0x300u);
        w32(0x001FFB5Cu, 0x400u);
        w32(0x001FFB60u, 0x500u);
        w32(0x001FFBC0u, 0u);
        w32(kAllocBumpScratch, 0u);
    };

    // 00186814: tree_add_entry allocates four-byte arena object, two nodes and
    // their metadata entries, appending the directory and ".." nodes.
    constexpr std::uint32_t kTreeFour = 0x00800000u;
    constexpr std::uint32_t kTreeAddNode1 = 0x00480200u;
    constexpr std::uint32_t kTreeAddMeta1 = 0x00481100u;
    constexpr std::uint32_t kTreeAddNode2 = 0x00482200u;
    constexpr std::uint32_t kTreeAddMeta2 = 0x00483100u;
    auto setup_tree_add = [&]() {
        setup_lifecycle_pools();
        write_cstr(kStrAlpha, "levels");
        w32(kListHead, 0u);
        fill32(kTreeFour, 8u, 0xAAAAAAAAu);
        fill32(kTreeAddNode1, 24u, 0xBBBBBBBBu);
        fill32(kTreeAddMeta1, 32u, 0xCCCCCCCCu);
        fill32(kTreeAddNode2, 24u, 0xDDDDDDDDu);
        fill32(kTreeAddMeta2, 32u, 0xEEEEEEEEu);
    };
    run("00186814 tree add entry appends nodes", "0021", gen::unit_0021,
        0x00186814u, {kListHead, kStrAlpha, 0, 0}, setup_tree_add,
        [](std::uint32_t head, std::uint32_t name, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_add_entry(head, name); },
        true, {{kListHead, 4}, {kTreeFour, 4}, {kTreeAddNode1, 24},
               {kTreeAddMeta1, 32}, {kTreeAddNode2, 24},
               {kTreeAddMeta2, 32}});

    // 001855B8: make_entry walks the path, optionally adds an entry to the
    // current directory list, then restores the original root directory.
    auto setup_make_entry_existing = [&]() { setup_named_tree(); };
    auto setup_make_entry_missing = [&]() {
        setup_named_tree();
        write_cstr(kStrOmega, "missing");
        setup_lifecycle_pools();
        fill32(kTreeFour, 8u, 0xAAAAAAAAu);
        fill32(kTreeAddNode1, 24u, 0xBBBBBBBBu);
        fill32(kTreeAddMeta1, 32u, 0xCCCCCCCCu);
        fill32(kTreeAddNode2, 24u, 0xDDDDDDDDu);
        fill32(kTreeAddMeta2, 32u, 0xEEEEEEEEu);
    };
    auto setup_make_entry_multi_existing = [&]() { setup_named_tree(); };
    auto setup_make_entry_multi_missing = [&]() {
        setup_named_tree();
        write_cstr(kPathA, "levels/newleaf");
        setup_lifecycle_pools();
        fill32(kTreeFour, 8u, 0xAAAAAAAAu);
        fill32(kTreeAddNode1, 24u, 0xBBBBBBBBu);
        fill32(kTreeAddMeta1, 32u, 0xCCCCCCCCu);
        fill32(kTreeAddNode2, 24u, 0xDDDDDDDDu);
        fill32(kTreeAddMeta2, 32u, 0xEEEEEEEEu);
    };
    run("001855b8 make entry existing single", "0021", gen::unit_0021,
        0x001855B8u, {kObj, kStrAlpha, 0, 0}, setup_make_entry_existing,
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_make_entry(obj, path); },
        true, {{kObj, 16}, {kListHead, 8}, {kListHead2, 8},
               {kListNode1, 24}, {kMeta1, 16}});
    run("001855b8 make entry missing single", "0021", gen::unit_0021,
        0x001855B8u, {kObj, kStrOmega, 0, 0}, setup_make_entry_missing,
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_make_entry(obj, path); },
        true, {{kObj, 16}, {kListHead, 8}, {kListNode1, 24},
               {kTreeFour, 8}, {kTreeAddNode1, 24}, {kTreeAddMeta1, 32},
               {kTreeAddNode2, 24}, {kTreeAddMeta2, 32}});
    run("001855b8 make entry existing multi", "0021", gen::unit_0021,
        0x001855B8u, {kObj, kPathA, 0, 0}, setup_make_entry_multi_existing,
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_make_entry(obj, path); },
        true, {{kObj, 16}, {kListHead, 8}, {kListHead2, 8},
               {kListNode1, 24}, {kListNode2, 24}, {kMeta1, 16},
               {kMeta2, 16}});
    run("001855b8 make entry missing multi", "0021", gen::unit_0021,
        0x001855B8u, {kObj, kPathA, 0, 0}, setup_make_entry_multi_missing,
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_make_entry(obj, path); },
        true, {{kObj, 16}, {kListHead, 8}, {kListHead2, 8},
               {kListNode2, 24}, {kTreeFour, 8}, {kTreeAddNode1, 24},
               {kTreeAddMeta1, 32}, {kTreeAddNode2, 24},
               {kTreeAddMeta2, 32}});

    // 00185780: tweak lookup walks the path and restores root only when a
    // matching node was found.
    run("00185780 tweak entry multi tag4", "0021", gen::unit_0021,
        0x00185780u, {kObj, kPathA, 0, 0},
        [&]() {
            setup_named_tree();
            ps2::st16(kMeta2, 4u);
            w32(kMeta2 + 8u, 0x1234ABCDu);
        },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_get_tweak_entry(obj, path); },
        true, {{kObj, 16}, {kListHead, 8}, {kListHead2, 8},
               {kListNode1, 24}, {kListNode2, 24}, {kMeta2, 16}});
    run("00185780 tweak entry multi missing leaves root", "0021",
        gen::unit_0021, 0x00185780u, {kObj, kPathA, 0, 0},
        [&]() {
            setup_named_tree();
            write_cstr(kPathA, "levels/missing");
        },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_get_tweak_entry(obj, path); },
        true, {{kObj, 16}, {kListHead, 8}, {kListHead2, 8},
               {kListNode1, 24}, {kListNode2, 24}});

    // 0018627C: path_remove_node resolves a path, removes the matching node
    // (or no-op for node 0), and restores the original root.
    run("0018627c remove missing single", "0021", gen::unit_0021,
        0x0018627Cu, {kObj, kStrOmega, 0, 0},
        [&]() {
            setup_named_tree();
            write_cstr(kStrOmega, "missing");
        },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t,
           std::uint32_t) { return kd::vfs_path_remove_node(obj, path); },
        true, {{kObj, 16}, {kListHead, 8}, {kListHead2, 8},
               {kListNode1, 24}, {kListNode2, 24}});
    run("0018627c remove existing multi", "0021", gen::unit_0021,
        0x0018627Cu, {kObj, kPathA, 0, 0},
        [&]() {
            setup_named_tree();
            setup_lifecycle_pools();
            fill32(kMeta2, 16u, 0u);
            w32(kMeta2 + 4u, 2u);
            fill32(kListNode2, 24u, 0u);
            w32(kListNode2 + 12u, 0u);
            w32(kListNode2 + 16u, kMeta2);
        },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t,
           std::uint32_t) { return kd::vfs_path_remove_node(obj, path); },
        true, {{kObj, 16}, {kListHead, 8}, {kListHead2, 8},
               {kListNode1, 24}, {kListNode2, 24}, {kMeta2, 16}});
    run("0018627c remove missing multi", "0021", gen::unit_0021,
        0x0018627Cu, {kObj, kPathA, 0, 0},
        [&]() {
            setup_named_tree();
            write_cstr(kPathA, "levels/missing");
            setup_lifecycle_pools();
            fill32(kListNode2, 24u, 0u);
            w32(kListNode2 + 12u, 0u);
            w32(kListNode2 + 16u, kMeta2);
        },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t,
           std::uint32_t) { return kd::vfs_path_remove_node(obj, path); },
        true, {{kObj, 16}, {kListHead, 8}, {kListHead2, 8},
               {kListNode1, 24}, {kListNode2, 24}});

    // 00186310: enter_by_node resolves the node's metadata descriptor and
    // installs it as the active root when nonzero.
    constexpr std::uint32_t kEnterNode = 0x00380000u;
    constexpr std::uint32_t kEnterMeta = 0x00380100u;
    run("00186310 enter by node zero target", "0021", gen::unit_0021,
        0x00186310u, {kObj, kEnterNode, 0, 0},
        [&]() {
            fill32(kObj, 4u, 0u);
            fill32(kEnterNode, 24u, 0u);
            w32(kEnterNode + 16u, kEnterMeta);
            fill32(kEnterMeta, 16u, 0u);
            ps2::st16(kEnterMeta, 0u);
            w32(kEnterMeta + 8u, 0x12345678u);
        },
        [](std::uint32_t obj, std::uint32_t node, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_enter_by_node(obj, node); },
        true, {{kObj, 16}, {kEnterNode, 24}, {kEnterMeta, 16}});
    run("00186310 enter by node installs root", "0021", gen::unit_0021,
        0x00186310u, {kObj, kEnterNode, 0, 0},
        [&]() {
            setup_lifecycle_pools();
            fill32(kObj, 4u, 0u);
            w32(kObj + 0u, kListHead);
            w32(kObj + 4u, 0u);
            w32(kObj + 8u, 0u);
            fill32(kListHead2, 8u, 0u);
            w32(kListHead2, kListNode2);
            fill32(kEnterNode, 24u, 0u);
            w32(kEnterNode + 16u, kEnterMeta);
            fill32(kEnterMeta, 16u, 0u);
            ps2::st16(kEnterMeta, 3u);
            w32(kEnterMeta + 8u, kListHead2);
        },
        [](std::uint32_t obj, std::uint32_t node, std::uint32_t,
           std::uint32_t) { return kd::vfs_tree_enter_by_node(obj, node); },
        true, {{kObj, 16}, {kListHead2, 8}, {kEnterNode, 24},
               {kEnterMeta, 16}});

    // 00186998: path_parent_meta finds ".." in the passed list, then looks in
    // that node's parent list for a node whose meta+8 equals the passed list.
    constexpr std::uint32_t kParentNode = 0x00382000u;
    constexpr std::uint32_t kParentMeta = 0x00382100u;
    constexpr std::uint32_t kParentChildList = 0x00383000u;
    constexpr std::uint32_t kParentMatchNode = 0x00384000u;
    constexpr std::uint32_t kParentMatchMeta = 0x00384100u;
    auto setup_parent_meta = [&]() {
        setup_fileio_strings();
        fill32(kListHead, 8u, 0u);
        w32(kListHead, kParentNode);
        fill32(kParentNode, 24u, 0u);
        w32(kParentNode + 12u, 0x001FF120u);
        w32(kParentNode + 16u, kParentMeta);
        fill32(kParentMeta, 16u, 0u);
        w32(kParentMeta + 8u, kParentChildList);
        fill32(kParentChildList, 8u, 0u);
        w32(kParentChildList, kParentMatchNode);
        fill32(kParentMatchNode, 24u, 0u);
        w32(kParentMatchNode + 16u, kParentMatchMeta);
        fill32(kParentMatchMeta, 16u, 0u);
        w32(kParentMatchMeta + 8u, kListHead);
    };
    run("00186998 parent meta found", "0021", gen::unit_0021, 0x00186998u,
        {kListHead, 0, 0, 0}, setup_parent_meta,
        [](std::uint32_t obj, std::uint32_t, std::uint32_t,
           std::uint32_t) { return kd::vfs_path_parent_meta(obj); },
        true, {{kListHead, 8}, {kParentNode, 24}, {kParentMeta, 16},
               {kParentChildList, 8}, {kParentMatchNode, 24},
               {kParentMatchMeta, 16}});
    run("00186998 parent meta missing dotdot", "0021", gen::unit_0021,
        0x00186998u, {kListHead, 0, 0, 0},
        [&]() {
            setup_parent_meta();
            w32(kListHead, 0u);
        },
        [](std::uint32_t obj, std::uint32_t, std::uint32_t,
           std::uint32_t) { return kd::vfs_path_parent_meta(obj); },
        true, {{kListHead, 8}, {kParentNode, 24}});
    run("00186998 parent meta no list match", "0021", gen::unit_0021,
        0x00186998u, {kListHead, 0, 0, 0},
        [&]() {
            setup_parent_meta();
            w32(kParentMatchMeta + 8u, kParentChildList);
        },
        [](std::uint32_t obj, std::uint32_t, std::uint32_t,
           std::uint32_t) { return kd::vfs_path_parent_meta(obj); },
        true, {{kListHead, 8}, {kParentChildList, 8},
               {kParentMatchNode, 24}, {kParentMatchMeta, 16}});

    // 00186778: list_remove_node updates the head slot when removing the head,
    // unlinks the node, and destroys it when node != 0.
    constexpr std::uint32_t kRemList = 0x00385000u;
    constexpr std::uint32_t kRemNodeA = 0x00385100u;
    constexpr std::uint32_t kRemNodeB = 0x00385200u;
    constexpr std::uint32_t kRemNodeC = 0x00385300u;
    constexpr std::uint32_t kRemMetaA = 0x00385400u;
    constexpr std::uint32_t kRemMetaB = 0x00385500u;
    constexpr std::uint32_t kRemGroup = 0x00385600u;
    run("00186778 remove head single node", "0021", gen::unit_0021,
        0x00186778u, {kRemList, kRemNodeA, 0, 0},
        [&]() {
            setup_lifecycle_pools();
            write_cstr(kStrZero, "zero");
            fill32(kRemList, 8u, 0u);
            w32(kRemList, kRemNodeA);
            fill32(kRemNodeA, 24u, 0u);
            w32(kRemNodeA + 0u, kRemGroup);
            w32(kRemNodeA + 12u, kStrZero);
            w32(kRemNodeA + 16u, kRemMetaA);
            fill32(kRemGroup, 12u, 0u);
            w32(kRemGroup + 8u, 5u);
            fill32(kRemMetaA, 16u, 0xAAAAAAAAu);
            ps2::st16(kRemMetaA, 0u);
            w32(kRemMetaA + 4u, 0u);
        },
        [](std::uint32_t head_slot, std::uint32_t node, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_list_remove_node(head_slot, node);
        },
        true, {{kRemList, 4}, {kRemNodeA, 24}, {kRemMetaA, 16},
               {kRemGroup, 12}});
    run("00186778 remove middle node", "0021", gen::unit_0021, 0x00186778u,
        {kRemList, kRemNodeB, 0, 0},
        [&]() {
            setup_lifecycle_pools();
            fill32(kRemList, 8u, 0u);
            w32(kRemList, kRemNodeA);
            fill32(kRemNodeA, 24u, 0u);
            w32(kRemNodeA + 4u, kRemNodeB);
            fill32(kRemNodeB, 24u, 0u);
            w32(kRemNodeB + 4u, kRemNodeC);
            w32(kRemNodeB + 8u, kRemNodeA);
            w32(kRemNodeB + 16u, kRemMetaB);
            fill32(kRemNodeC, 24u, 0u);
            w32(kRemNodeC + 8u, kRemNodeB);
            fill32(kRemMetaB, 16u, 0u);
            ps2::st16(kRemMetaB, 0u);
            w32(kRemMetaB + 4u, 2u);
        },
        [](std::uint32_t head_slot, std::uint32_t node, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_list_remove_node(head_slot, node);
        },
        true, {{kRemList, 4}, {kRemNodeA, 24}, {kRemNodeB, 24},
               {kRemNodeC, 24}, {kRemMetaB, 16}});
    run("00186778 remove head with successor", "0021", gen::unit_0021,
        0x00186778u, {kRemList, kRemNodeA, 0, 0},
        [&]() {
            setup_lifecycle_pools();
            fill32(kRemList, 8u, 0u);
            w32(kRemList, kRemNodeA);
            fill32(kRemNodeA, 24u, 0u);
            w32(kRemNodeA + 4u, kRemNodeB);
            fill32(kRemNodeB, 24u, 0u);
            w32(kRemNodeB + 8u, kRemNodeA);
            fill32(kRemMetaA, 16u, 0u);
            ps2::st16(kRemMetaA, 0u);
            w32(kRemMetaA + 4u, 2u);
        },
        [](std::uint32_t head_slot, std::uint32_t node, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_list_remove_node(head_slot, node);
        },
        true, {{kRemList, 4}, {kRemNodeA, 24}, {kRemNodeB, 24},
               {kRemMetaA, 16}});

    // 001867C8: list_clear_nodes drains the list and returns the final removal
    // result (or the incoming r2 when already empty).
    run("001867c8 clear empty list", "0021", gen::unit_0021, 0x001867C8u,
        {kRemList, 0, 0, 0},
        [&]() {
            fill32(kRemList, 8u, 0u);
            w32(kRemList, 0u);
        },
        [](std::uint32_t head_slot, std::uint32_t initial, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_list_clear_nodes(head_slot, initial);
        },
        true, {{kRemList, 4}});
    run("001867c8 clear two node chain", "0021", gen::unit_0021,
        0x001867C8u, {kRemList, 0, 0, 0},
        [&]() {
            setup_lifecycle_pools();
            fill32(kRemList, 8u, 0u);
            w32(kRemList, kRemNodeA);
            fill32(kRemNodeA, 24u, 0u);
            w32(kRemNodeA + 4u, kRemNodeB);
            w32(kRemNodeA + 16u, kRemMetaA);
            fill32(kRemNodeB, 24u, 0u);
            w32(kRemNodeB + 8u, kRemNodeA);
            w32(kRemNodeB + 16u, kRemMetaB);
            fill32(kRemMetaA, 16u, 0u);
            ps2::st16(kRemMetaA, 0u);
            w32(kRemMetaA + 4u, 2u);
            fill32(kRemMetaB, 16u, 0u);
            ps2::st16(kRemMetaB, 0u);
            w32(kRemMetaB + 4u, 2u);
        },
        [](std::uint32_t head_slot, std::uint32_t initial, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_list_clear_nodes(head_slot, initial);
        },
        true, {{kRemList, 4}, {kRemNodeA, 24}, {kRemNodeB, 24},
               {kRemMetaA, 16}, {kRemMetaB, 16}});

    // 00185BA4: node destruction decrements group count, frees pool entry,
    // releases metadata, and conditionally frees the node by flags bit 0.
    constexpr std::uint32_t kDestroyNode = 0x00386000u;
    constexpr std::uint32_t kDestroyMeta = 0x00386100u;
    constexpr std::uint32_t kDestroyGroup = 0x00386200u;
    run("00185ba4 destroy full branch", "0021", gen::unit_0021, 0x00185BA4u,
        {kDestroyNode, 7u, 0, 0},
        [&]() {
            setup_lifecycle_pools();
            write_cstr(kStrZero, "zero");
            fill32(kDestroyNode, 24u, 0u);
            w32(kDestroyNode + 0u, kDestroyGroup);
            w32(kDestroyNode + 12u, kStrZero);
            w32(kDestroyNode + 16u, kDestroyMeta);
            fill32(kDestroyGroup, 12u, 0u);
            w32(kDestroyGroup + 8u, 5u);
            fill32(kDestroyMeta, 16u, 0xAAAAAAAAu);
            ps2::st16(kDestroyMeta, 0u);
            w32(kDestroyMeta + 4u, 0u);
        },
        [](std::uint32_t node, std::uint32_t flags, std::uint32_t,
           std::uint32_t) { return kd::vfs_node_destroy(node, flags); },
        true, {{kDestroyNode, 24}, {kDestroyMeta, 16}, {kDestroyGroup, 12}});
    run("00185ba4 destroy flags even keeps metadata", "0021", gen::unit_0021,
        0x00185BA4u, {kDestroyNode, 2u, 0, 0},
        [&]() {
            setup_lifecycle_pools();
            fill32(kDestroyNode, 24u, 0u);
            w32(kDestroyNode + 16u, kDestroyMeta);
            fill32(kDestroyMeta, 16u, 0xAAAAAAAAu);
            ps2::st16(kDestroyMeta, 0u);
            w32(kDestroyMeta + 4u, 2u);
        },
        [](std::uint32_t node, std::uint32_t flags, std::uint32_t,
           std::uint32_t) { return kd::vfs_node_destroy(node, flags); },
        true, {{kDestroyNode, 24}, {kDestroyMeta, 16}});

    // 00186AA8: metadata descriptor follows tag 1 callback and tag 3 direct
    // paths; fn==0 or other tags yield 0.
    constexpr std::uint32_t kDescNode = 0x00387000u;
    constexpr std::uint32_t kDescMeta = 0x00387100u;
    auto setup_desc = [&](std::uint16_t tag, std::uint32_t fn) {
        fill32(kDescNode, 24u, 0xAAAAAAAAu);
        w32(kDescNode + 16u, kDescMeta);
        fill32(kDescMeta, 32u, 0xBBBBBBBBu);
        ps2::st16(kDescMeta, tag);
        w32(kDescMeta + 8u, fn);
        w32(kDescMeta + 12u, 0x11111111u);
        w32(kDescMeta + 16u, 0x22222222u);
        w32(kDescMeta + 20u, 0x33333333u);
    };
    auto check_desc = [&](std::uint32_t node, std::uint32_t, std::uint32_t,
                          std::uint32_t) {
        return kd::vfs_meta_descriptor(node);
    };
    run("00186aa8 descriptor fn zero", "0021", gen::unit_0021, 0x00186AA8u,
        {kDescNode, 0, 0, 0}, [&]() { setup_desc(3u, 0u); }, check_desc,
        true, {{kDescNode, 24}, {kDescMeta, 32}});
    run("00186aa8 descriptor tag3 direct", "0021", gen::unit_0021,
        0x00186AA8u, {kDescNode, 0, 0, 0},
        [&]() { setup_desc(3u, 0x12345678u); }, check_desc,
        true, {{kDescNode, 24}, {kDescMeta, 32}});
    run("00186aa8 descriptor other tag", "0021", gen::unit_0021,
        0x00186AA8u, {kDescNode, 0, 0, 0},
        [&]() { setup_desc(2u, 0x12345678u); }, check_desc,
        true, {{kDescNode, 24}, {kDescMeta, 32}});
    run("00186aa8 descriptor tag1 callback leaves tag", "0021",
        gen::unit_0021, 0x00186AA8u, {kDescNode, 0, 0, 0},
        [&]() { setup_desc(1u, 0x00180000u); }, check_desc,
        true, {{kDescNode, 24}, {kDescMeta, 32}});
    run("00186aa8 descriptor tag1 callback sets tag3", "0021",
        gen::unit_0021, 0x00186AA8u, {kDescNode, 0, 0, 0},
        [&]() {
            setup_desc(1u, 0x00190000u);
            w32(kDescMeta + 12u, kDescMeta);
        },
        check_desc, true, {{kDescNode, 24}, {kDescMeta, 32}});

    // 00186548: per-frame state update driven by status flags from
    // 00183AE8/00183B14(input_state) that updates obj+300/+304 and navigates.
    constexpr std::uint32_t kFrameObj = 0x00388000u;
    constexpr std::uint32_t kInputState = 0x00388200u;
    constexpr std::uint32_t kInputBase = 0x001E6F00u;
    auto setup_frame_flags = [&](std::uint32_t down, std::uint32_t up) {
        fill32(kFrameObj, 320u, 0u);
        w32(0x001FF798u, kInputState);
        w32(kInputState, 0u);
        fill32(kInputBase, 64u, 0u);
        w32(kInputBase + 40u, up);
        w32(kInputBase + 44u, up ^ down);
    };
    auto check_frame = [](std::uint32_t obj, std::uint32_t, std::uint32_t,
                          std::uint32_t) {
        return kd::vfs_frame_update_00186548(obj);
    };
    run("00186548 frame reset toggles", "0021", gen::unit_0021, 0x00186548u,
        {kFrameObj, 0, 0, 0},
        [&]() {
            setup_frame_flags(0x5000u, 0x5000u);
            w32(kFrameObj + 300u, 5u);
            w32(kFrameObj + 304u, 20u);
        },
        check_frame, true, {{kFrameObj, 16}, {kFrameObj + 300u, 8}});
    run("00186548 frame low flag loops", "0021", gen::unit_0021,
        0x00186548u, {kFrameObj, 0, 0, 0},
        [&]() {
            setup_frame_flags(5u, 5u);
            w32(kFrameObj + 300u, 7u);
            w32(kFrameObj + 304u, 9u);
        },
        check_frame, true, {{kFrameObj, 16}, {kFrameObj + 300u, 8}});
    constexpr std::uint32_t kNavNode = 0x00389000u;
    constexpr std::uint32_t kNavMeta = 0x00389100u;
    run("00186548 frame navigate enter twice", "0021", gen::unit_0021,
        0x00186548u, {kFrameObj, 0, 0, 0},
        [&]() {
            setup_frame_flags(0x58u, 0x58u);
            setup_lifecycle_pools();
            write_cstr(0x001FF120u, "..");
            fill32(kListHead, 8u, 0u);
            w32(kListHead, kListNode1);
            fill32(kListHead2, 8u, 0u);
            w32(kListHead2, kNavNode);
            fill32(kNavNode, 24u, 0u);
            w32(kNavNode + 12u, 0x001FF120u);
            w32(kNavNode + 16u, kNavMeta);
            fill32(kNavMeta, 32u, 0u);
            ps2::st16(kNavMeta, 3u);
            w32(kNavMeta + 8u, kListHead2);
            fill32(kFrameObj, 16u, 0u);
            w32(kFrameObj + 0u, kListHead);
            w32(kFrameObj + 4u, kListHead);
            w32(kFrameObj + 8u, kNavNode);
            w32(kFrameObj + 300u, 0u);
            w32(kFrameObj + 304u, 15u);
        },
        check_frame, true, {{kFrameObj, 16}, {kFrameObj + 300u, 8},
                            {kListHead2, 8}, {kNavNode, 24},
                            {kNavMeta, 32}});
    run("00186548 frame down decay", "0021", gen::unit_0021, 0x00186548u,
        {kFrameObj, 0, 0, 0},
        [&]() {
            setup_frame_flags(0u, 4096u);
            w32(kFrameObj + 300u, 0xFFFFFFE2u);
            w32(kFrameObj + 304u, 15u);
        },
        check_frame, true, {{kFrameObj, 16}, {kFrameObj + 300u, 8}});
    run("00186548 frame up increment short", "0021", gen::unit_0021,
        0x00186548u, {kFrameObj, 0, 0, 0},
        [&]() {
            setup_frame_flags(0u, 16384u);
            w32(kFrameObj + 300u, 10u);
            w32(kFrameObj + 304u, 9u);
        },
        check_frame, true, {{kFrameObj, 16}, {kFrameObj + 300u, 8}});
    run("00186548 frame up decay", "0021", gen::unit_0021, 0x00186548u,
        {kFrameObj, 0, 0, 0},
        [&]() {
            setup_frame_flags(0u, 16384u);
            w32(kFrameObj + 300u, 30u);
            w32(kFrameObj + 304u, 15u);
        },
        check_frame, true, {{kFrameObj, 16}, {kFrameObj + 300u, 8}});
    run("00186548 frame decay clamp minimum", "0021", gen::unit_0021,
        0x00186548u, {kFrameObj, 0, 0, 0},
        [&]() {
            setup_frame_flags(0u, 16384u);
            w32(kFrameObj + 300u, 30u);
            w32(kFrameObj + 304u, 1u);
        },
        check_frame, true, {{kFrameObj, 16}, {kFrameObj + 300u, 8}});

    // ---- recursive node navigation helpers (00185CA0 / 00185D54 / 00185DC8) ----
    constexpr std::uint32_t kStepObj = 0x00390000u;
    constexpr std::uint32_t kStepP = 0x00390100u;
    constexpr std::uint32_t kStepQ = 0x00390200u;
    constexpr std::uint32_t kStepR = 0x00390300u;
    auto setup_step_base = [&]() {
        fill32(kStepObj, 320u, 0u);
        fill32(kStepP, 16u, 0xAAAAAAAAu);
        fill32(kStepQ, 16u, 0xBBBBBBBBu);
        fill32(kStepR, 16u, 0xCCCCCCCCu);
        w32(kStepObj + 8u, kStepP);
        w32(kStepObj + 296u, 0xA5A5A5A5u);
    };
    const std::initializer_list<std::pair<std::uint32_t, std::uint32_t>> step_ranges{
        {kStepObj, 16u}, {kStepObj + 296u, 4u}, {kStepP, 16u},
        {kStepQ, 16u}, {kStepR, 16u}};
    auto check_ca0 = [](std::uint32_t obj, std::uint32_t, std::uint32_t,
                        std::uint32_t) {
        return kd::vfs_node_step_00185ca0(obj);
    };
    auto check_d54 = [](std::uint32_t obj, std::uint32_t, std::uint32_t,
                        std::uint32_t) {
        return kd::vfs_node_step_00185d54(obj);
    };
    auto check_dc8 = [](std::uint32_t obj, std::uint32_t, std::uint32_t,
                        std::uint32_t) {
        return kd::vfs_node_step_00185dc8(obj);
    };
    run("00185ca0 no child clears state", "0021", gen::unit_0021,
        0x00185CA0u, {kStepObj, 0, 0, 0},
        [&]() { setup_step_base(); w32(kStepP + 4u, 0u); w32(kStepP, 0u); },
        check_ca0, true, step_ranges);
    run("00185ca0 link zero selects node", "0021", gen::unit_0021,
        0x00185CA0u, {kStepObj, 0, 0, 0},
        [&]() {
            setup_step_base();
            w32(kStepP + 4u, kStepQ);
            w32(kStepQ + 0u, 0u);
        },
        check_ca0, true, step_ranges);
    run("00185ca0 link value path", "0021", gen::unit_0021,
        0x00185CA0u, {kStepObj, 0, 0, 0},
        [&]() {
            setup_step_base();
            w32(kStepP + 4u, kStepQ);
            w32(kStepQ + 0u, kStepR);
            w32(kStepR + 0u, 2u);
            w32(kStepR + 4u, 5u);
        },
        check_ca0, true, step_ranges);
    run("00185ca0 recursive fallback", "0021", gen::unit_0021,
        0x00185CA0u, {kStepObj, 0, 0, 0},
        [&]() {
            setup_step_base();
            w32(kStepP + 4u, kStepQ);
            w32(kStepQ + 0u, kStepR);
            w32(kStepQ + 4u, 0u);
            w32(kStepR + 4u, 0u);
            w32(kStepQ + 8u, 0u);
        },
        check_ca0, true, step_ranges);

    run("00185d54 no next clears state", "0021", gen::unit_0021,
        0x00185D54u, {kStepObj, 0, 0, 0},
        [&]() {
            setup_step_base();
            w32(kStepP + 8u, 0u);
        },
        check_d54, true, step_ranges);
    run("00185d54 next zero link", "0021", gen::unit_0021,
        0x00185D54u, {kStepObj, 0, 0, 0},
        [&]() {
            setup_step_base();
            w32(kStepP + 8u, kStepQ);
            w32(kStepQ + 0u, 0u);
        },
        check_d54, true, step_ranges);
    run("00185d54 recursive fallback", "0021", gen::unit_0021,
        0x00185D54u, {kStepObj, 0, 0, 0},
        [&]() {
            setup_step_base();
            w32(kStepP + 8u, kStepQ);
            w32(kStepQ + 0u, kStepR);
            w32(kStepR + 4u, 0u);
            w32(kStepQ + 8u, 0u);
        },
        check_d54, true, step_ranges);
    run("00185d54 next value path", "0021", gen::unit_0021,
        0x00185D54u, {kStepObj, 0, 0, 0},
        [&]() {
            setup_step_base();
            w32(kStepP + 8u, kStepQ);
            w32(kStepQ + 0u, kStepR);
            w32(kStepR + 0u, 2u);
            w32(kStepR + 4u, 7u);
        },
        check_d54, true, step_ranges);

    run("00185dc8 no next leaf value", "0021", gen::unit_0021,
        0x00185DC8u, {kStepObj, 0, 0, 0},
        [&]() {
            setup_step_base();
            w32(kStepP + 8u, 0u);
            w32(kStepP + 0u, 0u);
        },
        check_dc8, true, step_ranges);
    run("00185dc8 no next calls ca0", "0021", gen::unit_0021,
        0x00185DC8u, {kStepObj, 0, 0, 0},
        [&]() {
            setup_step_base();
            w32(kStepP + 4u, 0u);
            w32(kStepP + 8u, 0u);
            w32(kStepP + 0u, kStepR);
            w32(kStepR + 4u, 0u);
        },
        check_dc8, true, step_ranges);
    run("00185dc8 no next link value", "0021", gen::unit_0021,
        0x00185DC8u, {kStepObj, 0, 0, 0},
        [&]() {
            setup_step_base();
            w32(kStepP + 8u, 0u);
            w32(kStepP + 0u, kStepR);
            w32(kStepR + 0u, 7u);
            w32(kStepR + 4u, 5u);
        },
        check_dc8, true, step_ranges);
    run("00185dc8 follows next chain", "0021", gen::unit_0021,
        0x00185DC8u, {kStepObj, 0, 0, 0},
        [&]() {
            setup_step_base();
            w32(kStepP + 8u, kStepQ);
            w32(kStepQ + 8u, 0u);
            w32(kStepQ + 0u, kStepR);
            w32(kStepR + 0u, 3u);
            w32(kStepR + 4u, 9u);
        },
        check_dc8, true, step_ranges);

    // ---- status formatting (00185E44) ----
    constexpr std::uint32_t kStatusDesc = 0x003A1000u;
    constexpr std::uint32_t kStatusMeta = 0x003A1100u;
    constexpr std::uint32_t kStatusDst = 0x003A1200u;
    constexpr std::uint32_t kStatusOut = 0x003A1300u;
    auto setup_status = [&](std::uint16_t tag) {
        load_elf_image();
        setup_fileio_strings();
        fill32(kStatusDesc, 24u, 0xAAAAAAAAu);
        w32(kStatusDesc + 16u, kStatusMeta);
        fill32(kStatusMeta, 16u, 0xBBBBBBBBu);
        ps2::st16(kStatusMeta, tag);
        fill32(kStatusDst, 64u, 0xCCCCCCCCu);
        fill32(kStatusOut, 4u, 0xDDDDDDDDu);
    };
    auto check_status = [](std::uint32_t obj, std::uint32_t desc,
                           std::uint32_t dst, std::uint32_t out1,
                           std::uint32_t out2, std::uint32_t out3) {
        return kd::vfs_format_status_00185e44(obj, desc, dst, out1, out2, out3);
    };
    const std::initializer_list<std::pair<std::uint32_t, std::uint32_t>> status_ranges{
        {kStatusDesc, 24u}, {kStatusMeta, 16u},
        {kStatusDst, 64u}, {kStatusOut, 4u}};
    for (std::uint16_t tag = 0; tag <= 5; ++tag) {
        char name[64];
        std::snprintf(name, sizeof name, "00185e44 status tag %u", tag);
        run(name, "0021", gen::unit_0021, 0x00185E44u,
            {0u, kStatusDesc, kStatusDst, kStatusOut},
            [&, tag]() { setup_status(tag); }, check_status, true,
            status_ranges, {kStatusOut + 1u, kStatusOut + 2u, 0u});
    }

    // ---- file entry builders / lookup helpers (00184488..00184998) ----
    auto setup_file_entry_env = [&]() {
        setup_named_tree();
        setup_lifecycle_pools();
        w32(0x001FF7D4u, kObj);
        w32(0x001FFB64u, 0x00700000u);
    };
    constexpr std::uint32_t kFeEntry44 = 0x00810160u;
    constexpr std::uint32_t kFeEntry48 = 0x00810180u;
    constexpr std::uint32_t kFeEntry52 = 0x008101A0u;
    constexpr auto kFeRanges44 = std::array<std::pair<std::uint32_t, std::uint32_t>, 11>{{
        {kObj, 16u}, {kListHead, 8u}, {kListHead2, 8u},
        {kListNode1, 24u}, {kListNode2, 24u}, {kFeEntry44, 44u},
        {0x00480200u, 24u}, {0x00481100u, 32u},
        {0x00100000u - 192u, 32u}, {0x0u, 4u}, {0x0u, 4u}}};
    auto check_fe4488 = [](std::uint32_t parent, std::uint32_t name,
                           std::uint32_t a2, std::uint32_t a3,
                           std::uint32_t f12, std::uint32_t f13,
                           std::uint32_t f14) {
        return kd::vfs_file_entry_create_00184488(parent, name, a2, a3, f12, f13,
                                                  f14);
    };
    run("00184488 file entry create", "0021", gen::unit_0021, 0x00184488u,
        {kStrAlpha, kStrBeta, 0x11111111u, 0x22222222u},
        [&]() {
            setup_file_entry_env();
            fill32(kFeEntry44, 44u, 0xEEEEEEEEu);
            fill32(0x00480200u, 24u, 0xDDDDDDDDu);
            fill32(0x00481100u, 32u, 0xCCCCCCCCu);
        },
        check_fe4488, true,
        {{kObj, 16u}, {kListHead, 8u}, {kListHead2, 8u},
         {kListNode1, 24u}, {kListNode2, 24u}, {kFeEntry44, 44u},
         {0x00480200u, 24u}, {0x00481100u, 32u},
         {0x00100000u - 192u, 32u}},
        {0x33333333u, 0x44444444u, 0x55555555u}, 0x00100000u,
        {0x33333333u, 0x44444444u, 0x55555555u});

    auto check_fe4540 = [](std::uint32_t parent, std::uint32_t name,
                           std::uint32_t a2, std::uint32_t a3,
                           std::uint32_t a4, std::uint32_t a5,
                           std::uint32_t a6) {
        return kd::vfs_file_entry_create_00184540(parent, name, a2, a3, a4, a5,
                                                  a6);
    };
    run("00184540 file entry create type2", "0021", gen::unit_0021,
        0x00184540u,
        {kStrAlpha, kStrBeta, 0x11111111u, 0x22222222u},
        [&]() {
            setup_file_entry_env();
            fill32(kFeEntry44, 44u, 0xEEEEEEEEu);
            fill32(0x00480200u, 24u, 0xDDDDDDDDu);
            fill32(0x00481100u, 32u, 0xCCCCCCCCu);
        },
        check_fe4540, true,
        {{kObj, 16u}, {kListHead, 8u}, {kListHead2, 8u},
         {kListNode1, 24u}, {kListNode2, 24u}, {kFeEntry44, 44u},
         {0x00480200u, 24u}, {0x00481100u, 32u},
         {0x00100000u - 208u, 32u}},
        {0x33333333u, 0x44444444u, 0x55555555u});

    auto check_fe45fc = [](std::uint32_t parent, std::uint32_t name,
                           std::uint32_t a2, std::uint32_t a3,
                           std::uint32_t a4, std::uint32_t a5,
                           std::uint32_t a6) {
        return kd::vfs_file_entry_create_001845fc(parent, name, a2, a3, a4, a5,
                                                  a6);
    };
    run("001845fc file entry create type1", "0021", gen::unit_0021,
        0x001845FCu,
        {kStrAlpha, kStrBeta, 0x11111111u, 0x22222222u},
        [&]() {
            setup_file_entry_env();
            fill32(kFeEntry44, 44u, 0xEEEEEEEEu);
            fill32(0x00480200u, 24u, 0xDDDDDDDDu);
            fill32(0x00481100u, 32u, 0xCCCCCCCCu);
        },
        check_fe45fc, true,
        {{kObj, 16u}, {kListHead, 8u}, {kListHead2, 8u},
         {kListNode1, 24u}, {kListNode2, 24u}, {kFeEntry44, 44u},
         {0x00480200u, 24u}, {0x00481100u, 32u},
         {0x00100000u - 208u, 32u}},
        {0x33333333u, 0x44444444u, 0x55555555u});

    run("001846b8 file entry create array", "0021", gen::unit_0021,
        0x001846B8u,
        {kStrAlpha, kStrBeta, 0x11111111u, 0u},
        [&]() {
            setup_file_entry_env();
            fill32(kFeEntry52, 52u, 0xEEEEEEEEu);
            fill32(0x00480200u, 24u, 0xDDDDDDDDu);
            fill32(0x00481100u, 32u, 0xCCCCCCCCu);
        },
        [](std::uint32_t parent, std::uint32_t name, std::uint32_t a2,
           std::uint32_t) {
            return kd::vfs_file_entry_create_001846b8(parent, name, a2);
        },
        true,
        {{kObj, 16u}, {kListHead, 8u}, {kListHead2, 8u},
         {kListNode1, 24u}, {kListNode2, 24u}, {kFeEntry52, 52u},
         {0x00480200u, 24u}, {0x00481100u, 32u},
         {0x00100000u - 144u, 32u}});

    run("0018471c entry init fields", "0021", gen::unit_0021, 0x0018471Cu,
        {kFeEntry52, 0x12345678u, 0, 0},
        [&]() { fill32(kFeEntry52, 52u, 0xAAAAAAAAu); },
        [](std::uint32_t entry, std::uint32_t a1, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_file_entry_init_0018471c(entry, a1);
        },
        true, {{kFeEntry52, 48u}});

    constexpr std::uint32_t kFeNameSrc = 0x003A2000u;
    constexpr std::uint32_t kFeNameDst = 0x003A2100u;
    run("00184758 copy entry name", "0021", gen::unit_0021, 0x00184758u,
        {kFeEntry52, kFeNameDst, 0, 0},
        [&]() {
            fill32(kFeEntry52, 48u, 0u);
            w32(kFeEntry52 + 44u, kFeNameSrc);
            write_cstr(kFeNameSrc, "entry-name");
            fill32(kFeNameDst, 32u, 0xCCCCCCCCu);
        },
        [](std::uint32_t entry, std::uint32_t dst, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_entry_copy_name_00184758(entry, dst);
        },
        true, {{kFeEntry52, 48u}, {kFeNameDst, 32u}});
    run("0018477c copy entry name reversed", "0021", gen::unit_0021,
        0x0018477Cu, {kFeEntry52, kFeNameDst, 0, 0},
        [&]() {
            fill32(kFeEntry52, 48u, 0u);
            w32(kFeEntry52 + 44u, kFeNameSrc);
            write_cstr(kFeNameSrc, "entry-reversed");
            fill32(kFeNameDst, 32u, 0xCCCCCCCCu);
        },
        [](std::uint32_t entry, std::uint32_t dst, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_entry_copy_name_0018477c(entry, dst);
        },
        true, {{kFeEntry52, 48u}, {kFeNameDst, 32u}});

    constexpr std::uint32_t kFeTable = 0x003A3000u;
    run("00184798 file entry create from table", "0021", gen::unit_0021,
        0x00184798u,
        {kStrAlpha, kStrBeta, 0x22222222u, kFeTable},
        [&]() {
            setup_file_entry_env();
            fill32(kFeEntry48, 48u, 0xEEEEEEEEu);
            fill32(0x00480200u, 24u, 0xDDDDDDDDu);
            fill32(0x00481100u, 32u, 0xCCCCCCCCu);
            fill32(kFeTable, 16u, 0xAAAAAAAAu);
            w32(kFeTable + 0u, 0x1234u);
            w32(kFeTable + 4u, 0x5678u);
            w32(kFeTable + 8u, 0u);
        },
        [](std::uint32_t parent, std::uint32_t name, std::uint32_t a2,
           std::uint32_t array) {
            return kd::vfs_file_entry_create_00184798(parent, name, a2, array);
        },
        true,
        {{kObj, 16u}, {kListHead, 8u}, {kListHead2, 8u},
         {kListNode1, 24u}, {kListNode2, 24u}, {kFeEntry48, 48u},
         {0x00480200u, 24u}, {0x00481100u, 32u},
         {0x00100000u - 176u, 32u}, {kFeTable, 16u}});

    run("0018483c file entry create dedicated", "0021", gen::unit_0021,
        0x0018483Cu,
        {kStrAlpha, kStrBeta, 0x22222222u, kFeTable},
        [&]() {
            setup_file_entry_env();
            fill32(kFeEntry48, 48u, 0xEEEEEEEEu);
            fill32(0x00480200u, 24u, 0xDDDDDDDDu);
            fill32(0x00481100u, 32u, 0xCCCCCCCCu);
            fill32(kFeTable, 16u, 0xAAAAAAAAu);
            w32(kFeTable + 0u, 0x1234u);
            w32(kFeTable + 4u, 0u);
        },
        [](std::uint32_t parent, std::uint32_t name, std::uint32_t a2,
           std::uint32_t array) {
            return kd::vfs_file_entry_create_0018483c(parent, name, a2, array);
        },
        true,
        {{kObj, 16u}, {kListHead, 8u}, {kListHead2, 8u},
         {kListNode1, 24u}, {kListNode2, 24u}, {kFeEntry48, 48u},
         {0x00480200u, 24u}, {0x00481100u, 32u},
         {0x00100000u - 176u, 32u}, {kFeTable, 16u}});

    run("001848e4 init proxy entry", "0021", gen::unit_0021, 0x001848E4u,
        {kFeEntry52, 0x11111111u, kFeTable, 2u},
        [&]() { fill32(kFeEntry52, 52u, 0xAAAAAAAAu); },
        [](std::uint32_t entry, std::uint32_t a1, std::uint32_t array,
           std::uint32_t last_index) {
            return kd::vfs_file_entry_init_001848e4(entry, a1, array,
                                                    last_index);
        },
        true, {{kFeEntry52, 48u}});
    run("00184928 init direct entry", "0021", gen::unit_0021, 0x00184928u,
        {kFeEntry52, 0x11111111u, kFeTable, 2u},
        [&]() { fill32(kFeEntry52, 52u, 0xAAAAAAAAu); },
        [](std::uint32_t entry, std::uint32_t a1, std::uint32_t array,
           std::uint32_t last_index) {
            return kd::vfs_file_entry_init_00184928(entry, a1, array,
                                                    last_index);
        },
        true, {{kFeEntry52, 48u}});

    constexpr std::uint32_t kFeIndexCell = 0x003A2200u;
    constexpr std::uint32_t kFeNameSrc2 = 0x003A2300u;
    run("00184960 copy selected table name", "0021", gen::unit_0021,
        0x00184960u, {kFeEntry52, kFeNameDst, 0, 0},
        [&]() {
            fill32(kFeEntry52, 48u, 0u);
            fill32(kFeTable, 16u, 0xAAAAAAAAu);
            w32(kFeTable + 0u, kFeNameSrc);
            w32(kFeTable + 4u, kFeNameSrc2);
            write_cstr(kFeNameSrc, "first");
            write_cstr(kFeNameSrc2, "second");
            w32(kFeIndexCell, 1u);
            w32(kFeEntry52 + 28u, kFeIndexCell);
            w32(kFeEntry52 + 44u, kFeTable);
            fill32(kFeNameDst, 32u, 0xCCCCCCCCu);
        },
        [](std::uint32_t entry, std::uint32_t dst, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_entry_copy_selected_00184960(entry, dst);
        },
        true, {{kFeEntry52, 48u}, {kFeTable, 16u}, {kFeNameDst, 32u}});

    constexpr std::uint32_t kFeOutIndex = 0x003A2400u;
    auto setup_bind = [&](const char *query, std::uint32_t count) {
        fill32(kFeEntry52, 48u, 0u);
        fill32(kFeTable, 16u, 0xAAAAAAAAu);
        w32(kFeTable + 0u, kStrAlpha);
        w32(kFeTable + 4u, kStrBeta);
        w32(kFeTable + 8u, kStrGamma);
        write_cstr(kStrAlpha, "alpha");
        write_cstr(kStrBeta, "beta");
        write_cstr(kStrGamma, "gamma");
        write_cstr(kStrOmega, query);
        w32(kFeEntry52 + 36u, count);
        w32(kFeEntry52 + 44u, kFeTable);
        w32(kFeEntry52 + 28u, kFeOutIndex);
        w32(kFeOutIndex, 0xDEADBEEFu);
    };
    run("00184998 bind first table name", "0021", gen::unit_0021,
        0x00184998u, {kFeEntry52, kStrAlpha, 0, 0},
        [&]() { setup_bind("alpha", 2u); },
        [](std::uint32_t entry, std::uint32_t name, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_entry_bind_name_00184998(entry, name);
        },
        true, {{kFeEntry52, 48u}, {kFeTable, 16u}, {kFeOutIndex, 4u}});
    run("00184998 bind second table name", "0021", gen::unit_0021,
        0x00184998u, {kFeEntry52, kStrBeta, 0, 0},
        [&]() { setup_bind("beta", 2u); },
        [](std::uint32_t entry, std::uint32_t name, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_entry_bind_name_00184998(entry, name);
        },
        true, {{kFeEntry52, 48u}, {kFeTable, 16u}, {kFeOutIndex, 4u}});
    run("00184998 bind missing name", "0021", gen::unit_0021,
        0x00184998u, {kFeEntry52, kStrOmega, 0, 0},
        [&]() { setup_bind("omega", 2u); },
        [](std::uint32_t entry, std::uint32_t name, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_entry_bind_name_00184998(entry, name);
        },
        true, {{kFeEntry52, 48u}, {kFeTable, 16u}, {kFeOutIndex, 4u}});
    run("00184998 bind beyond last index", "0021", gen::unit_0021,
        0x00184998u, {kFeEntry52, kStrBeta, 0, 0},
        [&]() { setup_bind("beta", 0u); },
        [](std::uint32_t entry, std::uint32_t name, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_entry_bind_name_00184998(entry, name);
        },
        true, {{kFeEntry52, 48u}, {kFeTable, 16u}, {kFeOutIndex, 4u}});

    run("00184a14 tail call file entry create", "0021", gen::unit_0021,
        0x00184A14u, {kStrAlpha, kStrBeta, 0x22222222u, 0u},
        [&]() {
            setup_file_entry_env();
            fill32(kFeEntry48, 48u, 0xEEEEEEEEu);
            fill32(0x00480200u, 24u, 0xDDDDDDDDu);
            fill32(0x00481100u, 32u, 0xCCCCCCCCu);
            fill32(0x001FF7C8u, 8u, 0xAAAAAAAAu);
            w32(0x001FF7C8u + 0u, 0x1234u);
            w32(0x001FF7C8u + 4u, 0u);
        },
        [](std::uint32_t parent, std::uint32_t name, std::uint32_t a2,
           std::uint32_t array) {
            return kd::vfs_call_00184798(parent, name, a2, array);
        },
        true,
        {{kObj, 16u}, {kListHead, 8u}, {kListHead2, 8u},
         {kListNode1, 24u}, {kListNode2, 24u}, {kFeEntry48, 48u},
         {0x00480200u, 24u}, {0x00481100u, 32u},
         {0x001FF7C8u, 8u}, {0x00100000u - 192u, 32u}});

    // ---- tree enter/create/link wrappers (00185F6C / 00185FC4 / 0018605C /
    // 00186100 / 001861B0) ----
    constexpr std::uint32_t kTreeAllocNode = 0x00480200u;
    constexpr std::uint32_t kTreeAllocMeta = 0x00481100u;
    auto setup_tree_wrapper = [&]() {
        setup_named_tree();
        setup_lifecycle_pools();
        w32(0x001FF7D4u, kObj);
        fill32(kTreeAllocNode, 24u, 0xDDDDDDDDu);
        fill32(kTreeAllocMeta, 32u, 0xCCCCCCCCu);
    };
    run("00185f6c enter path found directory", "0021", gen::unit_0021,
        0x00185F6Cu, {kObj, kStrAlpha, 0, 0},
        [&]() {
            setup_tree_wrapper();
            ps2::st16(kMeta1, 3u);
            w32(kMeta1 + 8u, kListHead2);
        },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t,
           std::uint32_t) {
            return kd::vfs_tree_enter_path_00185f6c(obj, path);
        },
        true,
        {{kObj, 16u}, {kListHead, 8u}, {kListHead2, 8u},
         {kListNode1, 24u}, {kListNode2, 24u}, {kMeta1, 16u},
         {0x00100000u - 48u - 592u, 16u}});
    run("00185fc4 create file entry wrapper", "0021", gen::unit_0021,
        0x00185FC4u,
        {kObj, kStrAlpha, 0x11223344u, 0x0000ABCDu},
        [&]() {
            setup_tree_wrapper();
            fill32(0x00100000u - 96u - 592u, 16u, 0xEEEEEEEEu);
        },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t a2,
           std::uint32_t a3) {
            return kd::vfs_tree_create_00185fc4(obj, path, a2, a3);
        },
        true,
        {{kObj, 16u}, {kListHead, 8u}, {kListHead2, 8u},
         {kListNode1, 24u}, {kListNode2, 24u}, {kTreeAllocNode, 24u},
         {kTreeAllocMeta, 32u}, {0x00100000u - 96u - 592u, 16u}});
    run("0018605c create file entry wrapper 5arg", "0021", gen::unit_0021,
        0x0018605Cu,
        {kObj, kStrAlpha, 0x11223344u, 0x55667788u},
        [&]() {
            setup_tree_wrapper();
            fill32(0x00100000u - 112u - 592u, 16u, 0xEEEEEEEEu);
        },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t a2,
           std::uint32_t a3, std::uint32_t a4) {
            return kd::vfs_tree_create_0018605c(obj, path, a2, a3, a4);
        },
        true,
        {{kObj, 16u}, {kListHead, 8u}, {kListHead2, 8u},
         {kListNode1, 24u}, {kListNode2, 24u}, {kTreeAllocNode, 24u},
         {kTreeAllocMeta, 32u}, {0x00100000u - 112u - 592u, 16u}},
        {0x000000FDu, 0u, 0u});
    run("00186100 create file entry wrapper 6arg", "0021", gen::unit_0021,
        0x00186100u,
        {kObj, kStrAlpha, 0x11223344u, 0x55667788u},
        [&]() {
            setup_tree_wrapper();
            fill32(0x00100000u - 128u - 592u, 16u, 0xEEEEEEEEu);
        },
        [](std::uint32_t obj, std::uint32_t path, std::uint32_t a2,
           std::uint32_t a3, std::uint32_t a4, std::uint32_t a5) {
            return kd::vfs_tree_create_00186100(obj, path, a2, a3, a4, a5);
        },
        true,
        {{kObj, 16u}, {kListHead, 8u}, {kListHead2, 8u},
         {kListNode1, 24u}, {kListNode2, 24u}, {kTreeAllocNode, 24u},
         {kTreeAllocMeta, 32u}, {0x00100000u - 128u - 592u, 16u}},
        {0x99AABBCCu, 0x7FFFu, 0u});
    run("001861b0 link existing path", "0021", gen::unit_0021,
        0x001861B0u, {kObj, kStrBeta, kStrAlpha, 0},
        [&]() {
            setup_tree_wrapper();
            w32(kMeta1 + 4u, 2u);
            fill32(0x00100000u - 80u - 592u, 16u, 0xEEEEEEEEu);
        },
        [](std::uint32_t obj, std::uint32_t path_a, std::uint32_t path_b,
           std::uint32_t) {
            return kd::vfs_tree_link_001861b0(obj, path_a, path_b);
        },
        true,
        {{kObj, 16u}, {kListHead, 8u}, {kListHead2, 8u},
         {kListNode1, 24u}, {kListNode2, 24u}, {kMeta1, 16u},
         {kTreeAllocNode, 24u}, {0x00100000u - 80u - 592u, 16u}});
    run("001861b0 link missing path", "0021", gen::unit_0021,
        0x001861B0u, {kObj, kStrBeta, kStrOmega, 0},
        [&]() {
            setup_tree_wrapper();
            write_cstr(kStrOmega, "missing");
            fill32(0x0u, 32u, 0u);
            w32(0x0010u, kMeta1);
            fill32(0x00100000u - 80u - 592u, 16u, 0xEEEEEEEEu);
        },
        [](std::uint32_t obj, std::uint32_t path_a, std::uint32_t path_b,
           std::uint32_t) {
            return kd::vfs_tree_link_001861b0(obj, path_a, path_b);
        },
        true,
        {{kObj, 16u}, {kListHead, 8u}, {kListHead2, 8u},
         {kListNode1, 24u}, {kListNode2, 24u}, {kMeta1, 16u},
         {kTreeAllocNode, 24u}, {0x0u, 32u},
         {0x00100000u - 80u - 592u, 16u}});

    // ---- demo tree initializer (00185800) ----
    constexpr std::uint32_t kDemoObj = 0x003B0000u;
    run("00185800 init demo tree", "0021", gen::unit_0021, 0x00185800u,
        {0, 0, 0, 0},
        [&]() {
            load_elf_image();
            setup_lifecycle_pools();
            fill32(kDemoObj, 16u, 0u);
            w32(kDemoObj + 0u, 0x003B0100u);
            w32(kDemoObj + 4u, 0x003B0200u);
            w32(kDemoObj + 8u, 0u);
            fill32(0x003B0100u, 0x100u, 0u);
            w32(0x001FF7D4u, kDemoObj);
            w32(0x001FFB64u, 0x00700000u);
            fill32(0x001FF894u, 8u, 0xAAAAAAAAu);
            fill32(0x00800000u, 0x10200u, 0xDDDDDDDDu);
            fill32(0x00480000u, 0x20000u, 0xCCCCCCCCu);
        },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::vfs_init_demo_tree_00185800();
        },
        true,
        {{kDemoObj, 16u}, {0x001FF894u, 8u}, {0x00800000u, 0x10200u},
         {0x00480000u, 0x20000u}, {0x003B0200u, 4u}});

    // ---- WAD level loader (unit_000C, 001302EC) ----
    constexpr std::uint32_t kWadObj = 0x003C0000u;
    constexpr std::uint32_t kWadFrame = 0x00100000u - 288u;
    constexpr std::uint32_t kWadCbBase = 0x003D0000u;
    constexpr std::uint32_t kWadCbTableBase = 0x003D1000u;
    constexpr std::uint32_t kWadCbTable = 0x003D2000u;
    auto setup_wad_level = [&](bool swapped, bool preexisting,
                               std::uint32_t hud_flag, std::uint32_t hud_mode,
                               std::uint32_t callback, std::uint32_t level,
                               std::uint32_t counter) {
        setup_fileio_strings();
        fill32(kWadObj, 144u, 0u);
        const std::uint32_t sentinel = kWadObj + 104u;
        fill32(kWadObj + 116u, 28u, 0xAAAAAAAAu);
        w32(kWadObj + 112u, 0x001FFB40u);
        if (preexisting) {
            const std::uint32_t pre = kWadObj + 16u;
            w32(pre + 0u, sentinel);
            w32(pre + 4u, sentinel);
            w32(pre + 8u, 0x001FE150u);
            w32(sentinel + 0u, pre);
            w32(sentinel + 4u, pre);
        } else {
            w32(sentinel + 0u, sentinel);
            w32(sentinel + 4u, sentinel);
        }
        fill32(0x001FFC14u, 4u, 0x11111111u);
        fill32(0x001FFECC, 4u, 0x22222222u);
        fill32(0x001FF1B4u, 4u, 0x33333333u);
        fill32(0x001FCD8Cu, 4u, 0x44444444u);
        fill32(0x001FFE04u, 4u, 0x55555555u);
        fill32(0x001FFBC0u, 4u, 0x66666666u);
        w32(0x001FE810u, 0x00123456u);
        w32(0x001FE814u, kWadObj);
        w32(0x001FE818u, level);
        w32(0x001FE81Cu, counter);
        w32(0x001FFD7Cu, hud_flag);
        w32(0x001FFE00u, hud_mode);
        w32(0x001FFE08u, swapped ? 1u : 0u);
        w32(0x0020B380u, kWadCbBase);
        fill32(kWadCbBase, 96u, 0u);
        w32(kWadCbBase + 24u, kWadCbTableBase);
        w32(kWadCbBase + 56u, 2u);
        w32(kWadCbBase + 80u, 3u);
        fill32(kWadCbTableBase, 64u, 0u);
        w32(kWadCbTableBase + 2u * 16u, kWadCbTable);
        fill32(kWadCbTable, 32u, 0u);
        w32(kWadCbTable + 3u * 4u, callback);
        fill32(kWadFrame, 160u, 0xEEEEEEEEu);
        fill32(0x00480000u, 0x6000u, 0xCCCCCCCCu);
        g_open_result = 1u;
    };
    auto run_wad_level = [&](const char *name, bool swapped, bool preexisting,
                             std::uint32_t hud_flag, std::uint32_t hud_mode,
                             std::uint32_t callback, std::uint32_t level,
                             std::uint32_t counter) {
        run(name, "000C", gen::unit_000C, 0x001302ECu, {0u, 0u, 0u, 0u},
            [&]() {
                setup_wad_level(swapped, preexisting, hud_flag, hud_mode,
                                callback, level, counter);
            },
            [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
                return kd::wad_load_level_wads();
            },
            true,
            {{kWadObj, 144u}, {0x001FFBC0u, 4u}, {0x001FFC14u, 4u},
             {0x001FE818u, 4u}, {0x001FE81Cu, 4u}, {0x001FFECC, 4u},
             {0x001FF1B4u, 4u}, {0x001FCD8Cu, 4u}, {0x001FFE04u, 4u},
             {kWadFrame, 160u}, {0x00480000u, 0x6000u}});
    };
    run_wad_level("001302ec level load 1p", false, false, 0u, 0u, 0u, 7u, 3u);
    run_wad_level("001302ec level load 2ph callback", false, false, 2u, 2u,
                  0x00ABCDEFu, 12u, 5u);
    run_wad_level("001302ec level load 2pv preexisting", false, true, 2u, 3u,
                  0x00001234u, 1u, 9u);
    run_wad_level("001302ec swapped wrap", true, false, 0u, 0u, 0x00555555u,
                  4u, 10u);
    run_wad_level("001302ec swapped remainder zero", true, true, 2u, 4u, 0u,
                  9u, 22u);

    // ---- DB_WAD check helper (unit_000C, 00132EA4) ----
    constexpr std::uint32_t kDbTable = 0x003E0000u;
    auto setup_db_wad = [&](bool found) {
        setup_fileio_strings();
        setup_vfs_object();
        fill_name_buffers();
        fill32(0x0020B370u, 4u, 0x01020304u);
        fill32(0x002039F0u - 17408u, 4u, 0xAAAAAAAAu);
        fill32(0x002039F0u - 17404u, 4u, 0xBBBBBBBBu);
        fill32(kDbTable, 16u, 0xCCCCCCCCu);
        w32(0x002039F0u - 17408u, kDbTable);
        w32(0x002039F0u - 17404u, 2u);
        w32(kDbTable + 8u, found ? 0x003E1001u : 0x003E1000u);
    };
    auto run_db_wad = [&](const char *name, bool found) {
        run(name, "000C", gen::unit_000C, 0x00132EA4u, {0u, 0u, 0u, 0u},
            [&]() { setup_db_wad(found); },
            [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
                return kd::wad_check_db_wad();
            },
            true,
            {{0x0020B370u, 4u}, {0x002039F0u - 17408u, 8u},
             {kDbTable, 16u}, {0x001E87A0u, 64u}, {0x001E89A0u, 64u},
             {0x001FF7D4u, 4u}});
    };
    run_db_wad("00132ea4 db wad missing", false);
    run_db_wad("00132ea4 db wad found", true);

    // ---- WAD level loader helper (unit_000B, 0012F448) ----
    g_open_result = 1u;
    run("0012f448 load wad success", "000B", gen::unit_000B, 0x0012F448u,
        {7u, 0, 0, 0},
        []() {
            setup_fileio_strings();
            fill32(kWadBuf, 64u, 0xCCCCCCCCu);
            g_alloc_ptr = 0x00300000u;
        },
        [](std::uint32_t level, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::wad_load_level_file_helper(level);
        },
        true, {{kWadBuf, 64}});

    g_open_result = 0u;
    run("0012f448 load wad failure", "000B", gen::unit_000B, 0x0012F448u,
        {12u, 0, 0, 0},
        []() {
            setup_fileio_strings();
            fill32(kWadBuf, 64u, 0xDDDDDDDDu);
            g_alloc_ptr = 0x00300000u;
        },
        [](std::uint32_t level, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::wad_load_level_file_helper(level);
        },
        true, {{kWadBuf, 64}});
    g_open_result = 0u;

    return finish(failures, checks);
}
