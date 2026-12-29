// @units: 000A 000F 0013 0014
// Oracle checks for small leaf/table/stack/global helpers in units 000A,
// 000F, 0013, and 0014.
#include "ps2_verify.hpp"
#include "stack_1e7250.h"
#include "stack_1e7268.h"
#include "link_helpers.h"
#include "field_a8.h"
#include "table_helpers.h"

using namespace kdverify;

int main() {
    int checks = 0, failures = 0;
    auto run = [&](const char *name, const char *unit, ps2::UnitFn fn, std::uint32_t addr,
                   std::array<std::uint32_t, 4> args, auto setup, auto decomp, bool check_ret,
                   std::initializer_list<std::pair<std::uint32_t, std::uint32_t>> ranges,
                   std::uint32_t gp = 0x002039F0u) {
        ++checks;
        if (!check_case(name, unit, fn, addr, args, setup, decomp, check_ret, ranges, gp))
            ++failures;
    };

    // ---- unit_000F: push/pop array at 0x001E7250 with count at 0x001FEBB0 ----
    run("0013fccc push empty", "000F", gen::unit_000F, 0x0013FCCCu, {0x11223344u, 0, 0, 0},
        []() {
            w32(0x001FEBB0u, 0u);
            for (int i = 0; i < 4; ++i) w32(0x001E7250u + i * 4, 0xAAAAAAAAu);
        },
        [](std::uint32_t v, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::stack_1e7250_push(v);
            return 0u;
        },
        false, {{0x001FEBB0u, 4}, {0x001E7250u, 16}});

    run("0013fccc push index 2", "000F", gen::unit_000F, 0x0013FCCCu, {0x55667788u, 0, 0, 0},
        []() {
            w32(0x001FEBB0u, 2u);
            for (int i = 0; i < 4; ++i) w32(0x001E7250u + i * 4, 0xAAAAAAAAu + i);
        },
        [](std::uint32_t v, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::stack_1e7250_push(v);
            return 0u;
        },
        false, {{0x001FEBB0u, 4}, {0x001E7250u, 16}});

    run("0013fcf0 pop index 2", "000F", gen::unit_000F, 0x0013FCF0u, {0, 0, 0, 0},
        []() {
            w32(0x001FEBB0u, 2u);
            for (int i = 0; i < 4; ++i) w32(0x001E7250u + i * 4, 0x1000u + i);
        },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::stack_1e7250_pop();
        },
        true, {{0x001FEBB0u, 4}, {0x001E7250u, 16}});

    run("0013fd14 nonempty zero", "000F", gen::unit_000F, 0x0013FD14u, {0, 0, 0, 0},
        []() { w32(0x001FEBB0u, 0u); },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::stack_1e7250_nonempty();
        },
        true, {{0x001FEBB0u, 4}});

    run("0013fd14 nonempty five", "000F", gen::unit_000F, 0x0013FD14u, {0, 0, 0, 0},
        []() { w32(0x001FEBB0u, 5u); },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::stack_1e7250_nonempty();
        },
        true, {{0x001FEBB0u, 4}});

    run("0013fd20 reset globals", "000F", gen::unit_000F, 0x0013FD20u, {0, 0, 0, 0},
        []() {
            for (std::uint32_t a = 0x001FEB98u; a <= 0x001FEBB0u; a += 4) w32(a, 0xDEADBEEFu);
        },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::reset_globals_1feb98_1febb0();
            return 0u;
        },
        false, {{0x001FEB98u, 0x1C}});

    // ---- unit_0013: stack at base 0x001E7268 / globals 0x001FEEF8..0x001FEF00 ----
    run("0014c63c stack init", "0013", gen::unit_0013, 0x0014C63Cu, {0, 0, 0, 0},
        []() {
            w32(0x001FEEF8u, 0x11111111u);
            w32(0x001FEEFCu, 0x22222222u);
            w32(0x001FEF00u, 0x33333333u);
        },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::stack_1e7268_init();
            return 0u;
        },
        false, {{0x001FEEF8u, 12}});

    run("0014d210 peek index==limit", "0013", gen::unit_0013, 0x0014D210u, {0, 0, 0, 0},
        []() {
            w32(0x001FEEF8u, 0x001E7268u);
            w32(0x001FEEFCu, 7u);
            w32(0x001FEF00u, 7u);
            w32(0x001E7268u + 7u * 4u, 0xCAFEBABEu);
        },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::stack_1e7268_peek();
        },
        true, {{0x001FEEF8u, 12}});

    run("0014d210 peek index 2", "0013", gen::unit_0013, 0x0014D210u, {0, 0, 0, 0},
        []() {
            w32(0x001FEEF8u, 0x001E7268u);
            w32(0x001FEEFCu, 2u);
            w32(0x001FEF00u, 7u);
            for (int i = 0; i < 8; ++i) w32(0x001E7268u + i * 4u, 0x3000u + i);
        },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::stack_1e7268_peek();
        },
        true, {{0x001FEEF8u, 12}, {0x001E7268u, 32}});

    run("0014d2bc push index 7", "0013", gen::unit_0013, 0x0014D2BCu, {0xA0B0C0D0u, 0, 0, 0},
        []() {
            w32(0x001FEEF8u, 0x001E7268u);
            w32(0x001FEEFCu, 7u);
            w32(0x001FEF00u, 7u);
            for (int i = 0; i < 8; ++i) w32(0x001E7268u + i * 4u, 0xAAAAAAAAu);
        },
        [](std::uint32_t v, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::stack_1e7268_push(v);
            return 0u;
        },
        false, {{0x001FEEF8u, 12}, {0x001E7268u, 32}});

    run("0014d2dc pop index 1", "0013", gen::unit_0013, 0x0014D2DCu, {0, 0, 0, 0},
        []() {
            w32(0x001FEEF8u, 0x001E7268u);
            w32(0x001FEEFCu, 1u);
            w32(0x001FEF00u, 7u);
            for (int i = 0; i < 8; ++i) w32(0x001E7268u + i * 4u, 0x5000u + i);
        },
        [](std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::stack_1e7268_pop();
        },
        true, {{0x001FEEF8u, 12}, {0x001E7268u, 32}});

    run("0014cb30 splice 14 to 0", "0013", gen::unit_0013, 0x0014CB30u,
        {0x00310000u, 0x00320000u, 0, 0},
        []() {
            w32(0x00310000u + 0x14u, 0x00999999u);
            w32(0x00320000u + 0x00u, 0x00888888u);
        },
        [](std::uint32_t obj, std::uint32_t next, std::uint32_t, std::uint32_t) {
            kd::splice_node_14_to_0(obj, next);
            return 0u;
        },
        false, {{0x00310000u, 24}, {0x00320000u, 4}});

    // ---- unit_0014: object field +0xA8 accessors ----
    run("00151b84 field a8 clear", "0014", gen::unit_0014, 0x00151B84u,
        {0x00330000u, 0, 0, 0},
        []() { w32(0x00330000u + 0xA8u, 0x12345678u); },
        [](std::uint32_t obj, std::uint32_t, std::uint32_t, std::uint32_t) {
            kd::obj_field_a8_clear(obj);
            return 0u;
        },
        false, {{0x00330000u + 0xA8u, 4}});

    run("00151bc0 field a8 set one", "0014", gen::unit_0014, 0x00151BC0u,
        {0x00330000u, 0, 0, 0},
        []() { w32(0x00330000u + 0xA8u, 0x12345678u); },
        [](std::uint32_t obj, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::obj_field_a8_set_one(obj);
        },
        true, {{0x00330000u + 0xA8u, 4}});

    run("00151bcc field a8 get", "0014", gen::unit_0014, 0x00151BCCu,
        {0x00330000u, 0, 0, 0},
        []() { w32(0x00330000u + 0xA8u, 0xA1B2C3D4u); },
        [](std::uint32_t obj, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::obj_field_a8_get(obj);
        },
        true, {{0x00330000u + 0xA8u, 4}});

    run("00151bd4 field a8 set/get old", "0014", gen::unit_0014, 0x00151BD4u,
        {0x00330000u, 0x0BADF00Du, 0, 0},
        []() { w32(0x00330000u + 0xA8u, 0x11223344u); },
        [](std::uint32_t obj, std::uint32_t v, std::uint32_t, std::uint32_t) {
            return kd::obj_field_a8_set_get_old(obj, v);
        },
        true, {{0x00330000u + 0xA8u, 4}});

    run("00151bd4 field a8 set same value", "0014", gen::unit_0014, 0x00151BD4u,
        {0x00330000u, 0x77777777u, 0, 0},
        []() { w32(0x00330000u + 0xA8u, 0x77777777u); },
        [](std::uint32_t obj, std::uint32_t v, std::uint32_t, std::uint32_t) {
            return kd::obj_field_a8_set_get_old(obj, v);
        },
        true, {{0x00330000u + 0xA8u, 4}});

    // ---- unit_000A: table/address helpers ----
    run("0012b738 table 20aae8 record stride", "000A", gen::unit_000A, 0x0012B738u,
        {3u, 0, 0, 0},
        []() {
            w32(0x001FC8FCu, 0x00400000u);
            w32(0x0020AAE8u + 3u * 4u, 5u);
        },
        [](std::uint32_t index, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::table_20aae8_record_stride(index);
        },
        true, {{0x001FC8FCu, 4}, {0x0020AAE8u, 16}});

    run("0012b760 table 20ade0 entry ptr", "000A", gen::unit_000A, 0x0012B760u,
        {9u, 0, 0, 0},
        []() {},
        [](std::uint32_t index, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::table_20ade0_entry_ptr(index);
        },
        true, {});

    run("0012b78c table 1de930 entry ptr", "000A", gen::unit_000A, 0x0012B78Cu,
        {17u, 0, 0, 0},
        []() {},
        [](std::uint32_t index, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::table_1de930_entry_ptr(index);
        },
        true, {});

    run("0012b7b8 table 1dee98 load", "000A", gen::unit_000A, 0x0012B7B8u,
        {4u, 0, 0, 0},
        []() { w32(0x001DEE98u + 4u * 4u, 0xFACE1234u); },
        [](std::uint32_t index, std::uint32_t, std::uint32_t, std::uint32_t) {
            return kd::table_1dee98_load(index);
        },
        true, {{0x001DEE98u, 32}});

    return finish(failures, checks);
}
