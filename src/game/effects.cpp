// RAIN, PARTICLES and ROAD REFLECTIONS (game::Options), switched off in the game's own code:
// - the rain's draw, 0x202B80 (thiscall on the rain object, one argument, ret 4): run each frame by 0x20A570 under the
//   frame's render (0xADF60), it queues the falling streaks with the RAINDROP texture (+0x4D7C, set up by 0x2021C0)
// - the drops on the screen, 0xA6530 (cdecl, the view): the pass the render list (0xAC6F0) runs last for each view,
//   named "Rain Drop" for the profiler (0x2ED000)
// - the particle system's spawn, 0xAA2A0 (thiscall on the system at 0x3F6740, three arguments, ret 0xC): an emitter's
//   new particles from the Acid pools (0x3EA4F4, groups 0x3EA4F8). Its callers (the emitters' update 0xAAFF0, the
//   cars' 0x1CC7C0, the world's 0x42210 and 0x204B2B) take nothing back. Off, no particle is made; those alive run out,
//   but for the world's markers: the races' glow on the road (XEE_EVENT_CIRCUIT, _DRAG, _SPRINT ...), the shops', the
//   bank's, the DVDs'. They are particles too, and without them a race's start (the hidden ones above all) could not be
//   found. An emitter's definition (its +0x1C) holds its effect's name hash (bStringHash) at +0x10
// ROAD REFLECTIONS (game::Options): the frame's render (0xADF60) draws the world upside down into views 4 and 5
// (0x3F5C80, 0x3F5CF0, 0x70 apart: the players' road reflections) only while the dword at 0x39950C is set, which the
// game reads there and never writes (1 on the disc). The road still samples view 4's target (the view's +0x58, set by
// 0x9B650: colour surface +8, its data +4), so native/vulkan.cpp binds it black when off, not the last one drawn
// GLOW and MOTION BLUR (game::Options bloom, motion_blur), the frame's full screen passes, each drawn by 0xA4100 (cdecl:
// a flag, the texture, -1, the source and destination blends):
// - the glow, 0xAC560: the frame taken down (0xAC280), blurred (0xA9760, called from here alone) into 0x3E9768, which
//   goes back over the frame ONE + ONE. Off, the blur and that last pass are skipped; 0xAC560 still puts the frame's
//   own target back (0x2E98D0)
// - the motion blur, 0xA9180 (cdecl, the view), run by the frame's render (0xADF60): the frames before laid over this
//   one at a constant alpha (0x8003, 0x8004), at speed and with nitrous
#include "common/options.h"
#include "cpu/x86_ops.h"
#include "kernel/kernel.h"
#include "kernel/memory.h"

namespace {
constexpr uint32_t kRoadReflectionSwitch = 0x39950C;
constexpr uint32_t kReflectionViews[2] = {0x3F5C80, 0x3F5CF0};
constexpr uint32_t kViewTarget = 0x58;

// the colour data of a view's target, as a texture's address reads it
uint32_t TargetData(uint32_t target) {
    uint32_t surface = target ? kernel::R32(target + 8) : 0;
    return surface ? mem::VirtualFromPhysical(kernel::R32(surface + 4)) : 0;
}
}  // namespace

namespace game {
void EffectsFrame() {
    kernel::W32(kRoadReflectionSwitch, Opt().road_reflections ? 1 : 0);
    for (int i = 0; i < 2; i++) g_road_reflection[i] = TargetData(kernel::R32(kReflectionViews[i] + kViewTarget));
}
}  // namespace game

X86_EXTERN_FUNC(__imp__sub_00202B80);
X86_FUNC(sub_00202B80) {
    if (game::Opt().rain) {
        __imp__sub_00202B80(ctx, base);
        return;
    }
    kernel::Return(ctx, 0, 1);
}

X86_EXTERN_FUNC(__imp__sub_000A6530);
X86_FUNC(sub_000A6530) {
    if (game::Opt().rain) {
        __imp__sub_000A6530(ctx, base);
        return;
    }
    kernel::Return(ctx, 0, 0);
}

namespace {
constexpr uint32_t StringHash(const char* s) {
    uint32_t h = 0xFFFFFFFF;
    while (*s) h = h * 33 + uint8_t(*s++);
    return h;
}

// the world's markers (the disc's XEE_ effects), spawned with PARTICLES off
constexpr uint32_t kMarkers[] = {
    StringHash("XEE_EVENT_CIRCUIT"),     StringHash("XEE_EVENT_DRAG"),       StringHash("XEE_EVENT_DRIFT"),
    StringHash("XEE_EVENT_SPRINT"),      StringHash("XEE_EVENT_STREET"),     StringHash("XEE_EVENT_SUV"),
    StringHash("XEE_EVENT_URL"),         StringHash("XEE_WORLD_CHALLENGE"),  StringHash("XEE_EVENT_BODY"),
    StringHash("XEE_EVENT_CARLOT"),      StringHash("XEE_EVENT_GARAGE"),     StringHash("XEE_EVENT_GRAPHICS"),
    StringHash("XEE_EVENT_PERFORMANCE"), StringHash("XEE_EVENT_SPECIALTIES"), StringHash("XEE_BANK"),
    StringHash("XEE_DVD"),               StringHash("XEE_GAME_TIP"),         StringHash("XEE_SHOWCASE"),
};
static_assert(StringHash("XEE_EVENT_PERFORMANCE") == 0x9D175E33, "the game's bStringHash");
constexpr uint32_t kEmitterDef = 0x1C, kDefEffect = 0x10;

bool IsMarker(uint32_t emitter) {
    uint32_t def = emitter ? kernel::R32(emitter + kEmitterDef) : 0;
    if (!def) return false;
    uint32_t effect = kernel::R32(def + kDefEffect);
    for (uint32_t h : kMarkers)
        if (h == effect) return true;
    return false;
}
}  // namespace

X86_EXTERN_FUNC(__imp__sub_000AA2A0);
X86_FUNC(sub_000AA2A0) {
    // the emitter is the first argument, over the return address
    if (game::Opt().particles || IsMarker(kernel::R32(ctx.esp + 4))) {
        __imp__sub_000AA2A0(ctx, base);
        return;
    }
    kernel::Return(ctx, 0, 3);
}

namespace {
constexpr uint32_t kGlowTexture = 0x3E9768;
constexpr uint32_t kBlendOne = 1;
}  // namespace

X86_EXTERN_FUNC(__imp__sub_000A9180);
X86_FUNC(sub_000A9180) {
    if (game::Opt().motion_blur) {
        __imp__sub_000A9180(ctx, base);
        return;
    }
    kernel::Return(ctx, 0, 0);
}

X86_EXTERN_FUNC(__imp__sub_000A9760);
X86_FUNC(sub_000A9760) {
    if (game::Opt().bloom) {
        __imp__sub_000A9760(ctx, base);
        return;
    }
    kernel::Return(ctx, 0, 0);
}

X86_EXTERN_FUNC(__imp__sub_000A4100);
X86_FUNC(sub_000A4100) {
    // the arguments over the return address: the texture second, the blends fourth and fifth
    if (!game::Opt().bloom && kernel::R32(ctx.esp + 8) == kGlowTexture && kernel::R32(ctx.esp + 16) == kBlendOne &&
        kernel::R32(ctx.esp + 20) == kBlendOne) {
        kernel::Return(ctx, 0, 0);
        return;
    }
    __imp__sub_000A4100(ctx, base);
}
