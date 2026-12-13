// The game's main heap. 0x4F600 makes EA's pool 0 from one contiguous block of [0x38EE48] bytes (0x3700000, 55 MB of
// the console's 64), read nowhere else. Each track or free roam load has the streamer (0x4419E0, from 0x184730 through
// 0x1D5360) take one block of 17 to 18.5 MB from it ([0x357854] KB); after a few loads the heap was too cut up for
// it, 0x4EE60 found no room and 0x4F640 stopped on its int3 at 0x4F7BA. Our physical memory is 128 MB (the SDK's
// kPhysicalSize): the heap gets 32 MB more, the rest left for D3D, the sound and the kernel
#include "cpu/x86_ops.h"
#include "kernel/kernel.h"

X86_EXTERN_FUNC(__imp__sub_0004F600);
X86_FUNC(sub_0004F600) {
    constexpr uint32_t kHeapSize = 0x38EE48;
    kernel::W32(kHeapSize, 0x3700000 + 0x2000000);
    __imp__sub_0004F600(ctx, base);
}

// The heap's allocated list (pool +0xC head, +0x10 tail; a block's header 0x14 bytes before the pointer: next +0,
// prev +4, pool +8, mark 0x22 at +9) is linked by the alloc (0x4F640, after 0x4EE60 has let the pool's section go)
// and unlinked by the free (0x4F7D0, before 0x4ED90 takes it): neither under a lock. One CPU on the console; here two
// threads freeing neighbours, or one freeing while another allocates, left a block linked to a freed one, and the
// next unlink wrote its pointer into free memory: the check 0x4F1A0 (run after a race, 0x1EF650 > 0x4F360) found its
// 0xEE fill broken (int3 at 0x4F2F5), the free a block without its mark (int3 at 0x4F837, under the streamer's
// unload), the free list's walk garbage (0x4DB90). The alloc, the free and the check take one lock. Blocks of the
// allocators the streamer adds (the table at 0x3E3EB4, 0x4BD70) are theirs, called without it
#include <mutex>

namespace {
std::recursive_mutex g_heap;
constexpr uint32_t kAllocators = 0x3E3EB4;  // 8 entries: base +4, size +8, alloc +0xC, free +0x10

bool ForeignBlock(uint32_t p) {
    for (uint32_t i = 0; i < 8; i++) {
        uint32_t a = kernel::R32(kAllocators + i * 4);
        if (!a) continue;
        int32_t lo = int32_t(kernel::R32(a + 4)), hi = lo + int32_t(kernel::R32(a + 8));
        if (int32_t(p) >= lo && int32_t(p) < hi) return true;  // the free's own signed compare
    }
    return false;
}
}  // namespace

X86_EXTERN_FUNC(__imp__sub_0004F640);
X86_FUNC(sub_0004F640) {
    // cdecl (size, name, arg, flags): flags & 7 the pool
    if (kernel::R32(kAllocators + (kernel::R32(ctx.esp + 0x10) & 7) * 4)) {
        __imp__sub_0004F640(ctx, base);
        return;
    }
    std::lock_guard<std::recursive_mutex> hold(g_heap);
    __imp__sub_0004F640(ctx, base);
}

X86_EXTERN_FUNC(__imp__sub_0004F7D0);
X86_FUNC(sub_0004F7D0) {
    uint32_t p = kernel::R32(ctx.esp + 4);
    if (!p || ForeignBlock(p)) {
        __imp__sub_0004F7D0(ctx, base);
        return;
    }
    std::lock_guard<std::recursive_mutex> hold(g_heap);
    __imp__sub_0004F7D0(ctx, base);
}

X86_EXTERN_FUNC(__imp__sub_0004F1A0);
X86_FUNC(sub_0004F1A0) {
    std::lock_guard<std::recursive_mutex> hold(g_heap);
    __imp__sub_0004F1A0(ctx, base);
}
