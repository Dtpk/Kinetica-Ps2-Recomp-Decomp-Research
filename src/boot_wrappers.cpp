#include "boot_wrappers.h"
#include "kd_mem.h"
#include "list24.h"
#include "stack_1e7268.h"

namespace kd {

// 001000F0: calls 001C0AB0(0x001D7A88, 0x002001C8).
void init_list_node_1d7a88() {
    list24_insert_key_payload(0x001D7A88u, 0x002001C8u);
}

// 00100130: calls 001C0B08(0x001D7A88), discarding the return value.
void remove_list_key_1d7a88() {
    (void)list24_unlink_by_key(0x001D7A88u);
}

// 0014710C: stores r4 to gp-0x3d40; entry sets gp=0x002039F0, so address
// 0x001FFCB0.
void store_global_1ffcb0(std::uint32_t value) {
    st32(0x001FFCB0u, value);
}

// 00100008: PS2 entrypoint.  Clears the BSS-like range, stores boot_arg at
// 0x001D7A80, creates the thread/heap, flushes caches, runs boot init, then
// dispatches init_main_args and exits with its return value (0).
std::uint32_t entry_00100008(std::uint32_t boot_arg) {
    st32(0x001D7A80u, boot_arg);

    // The generated loop stores first, then tests the old pointer before
    // incrementing; consequently it also zeroes the 16-byte block at 0x20E150.
    std::uint32_t p = 0x001FFC00u;
    for (;;) {
        st32(p + 0u, 0u);
        st32(p + 4u, 0u);
        st32(p + 8u, 0u);
        st32(p + 12u, 0u);
        const bool more = p < 0x0020E144u;
        p += 16u;
        if (!more) break;
    }

    const std::uint32_t sp = syscall_setup_thread(
        0x002039F0u, 0x01FFFFF0u, 0u, 0x00200080u, 0x001000E8u);
    set_sp(sp);
    syscall_setup_heap(0x0020E144u, 0x00008000u);
    syscall_flush_cache(0u);
    (void)init_heap_like();
    enable_interrupts();

    const std::uint32_t boot_ptr = ld32(0x001D7A80u);
    store_global_1ffcb0(boot_ptr + 4u);

    const std::uint32_t argc = ld32(0x00200080u);
    (void)init_main_args(argc, 0x00200084u);
    syscall_exit(0u);
    return 0u;
}

// 001000E0: Exit(0) syscall wrapper.
void exit_001000e0() {
    syscall_exit(0u);
}

// 001000E8: ExitThread(r4) syscall wrapper.
void exit_thread_001000e8(std::uint32_t status) {
    syscall_exit_thread(status);
}

// 00147080: initializes stack_1e7268, computes the heap region bounds from
// 0x00216250 to 0x01FF7FEC, stores them at gp-15992/gp-15988, invokes the
// 0014C754 region initializer, peeks the stack, then installs the
// allocator/free hooks 0x0001998D at 0x001C1310/0x001C1338.
std::uint32_t init_heap_like() {
    stack_1e7268_init();

    const std::uint32_t end = 0x01FF0000u + 32748u;
    const std::uint32_t raw_base =
        (0x00010000u - 32512u) + (0x00210000u - 7868u);
    const std::uint32_t base = (raw_base + 15u) & 0xFFFFFFF0u;
    const std::uint32_t size = end - base;
    const std::uint32_t scratch = 0x00200000u - 5920u;

    st32(0x001FFB7Cu, end);
    st32(0x001FFB78u, base);
    call_0014c754(base, size, scratch, 0x40u);

    const std::uint32_t peeked = stack_1e7268_peek();
    constexpr std::uint32_t kAllocHookMagic = 0x0001998Du;
    st32(0x001C1338u, kAllocHookMagic);
    st32(0x001FFF34u, peeked);
    st32(0x001C1310u, kAllocHookMagic);
    return peeked;
}

// 00147114: main-argument dispatcher.  Calls 001BCFF0/00182B5C/001838B8,
// switches the stack pointer to 0x01FFFFF0 while storing the old SP at
// gp-15984 (0x001FFB80), calls 00146E90/001824F4/001825BC/00182590, then
// restores SP and returns 0.
std::uint32_t init_main_args(std::uint32_t argc, std::uint32_t argv) {
    call_001bcff0(argc, argv);
    const std::uint32_t boot_global = ld32(0x001FFCB0u);
    call_00182b5c(argc, argv, boot_global);
    call_001838b8();

    // The original prologue allocates 48 bytes and spills the resulting r29
    // (incoming SP - 48) to gp-15984 before switching to 0x01FFFFF0.
    const std::uint32_t saved_frame_sp = get_sp() - 48u;
    st32(0x001FFB80u, saved_frame_sp);
    set_sp(0x01FFFFF0u);
    call_00146e90();
    call_001824f4();
    call_001825bc();
    call_00182590();
    set_sp(saved_frame_sp + 48u);
    return 0u;
}

} // namespace kd
