#include "lib.hpp"
#include "nn/hid.hpp"
#include <cstdint>

static bool IsButtonHeld(uint64_t mask) {
    nn::hid::NpadFullKeyState pro{};
    nn::hid::NpadHandheldState handheld{};
    nn::hid::GetNpadState(&pro, 0);
    nn::hid::GetNpadState(&handheld, 0x20);
    return ((pro.mButtons.mData | handheld.mButtons.mData) & mask) != 0;
}

// Hook at 0x00181558 (replaces: ldr s0, [x19, #0x1a8])
// Hold R (0x80): copies max gauge ([x19 + 0x1ac]) into current gauge ([x19 + 0x1a8])
HOOK_DEFINE_INLINE(ReadMegaGaugeHook) {
    static void Callback(exl::hook::InlineCtx* ctx) {
        uintptr_t x19 = ctx->X[19];
        if (IsButtonHeld(0x80)) {
            float maxGauge = *reinterpret_cast<float*>(x19 + 0x1ac);
            *reinterpret_cast<float*>(x19 + 0x1a8) = maxGauge;
        }
    }
};

// Hook at 0x00200484 (replaces: str s1, [x19, #0x1a8])
// Hold D-Pad Up (0x2000): zeroes gauge ([x19 + 0x1a8]) to undo Mega cleanly
HOOK_DEFINE_INLINE(WriteMegaGaugeHook) {
    static void Callback(exl::hook::InlineCtx* ctx) {
        uintptr_t x19 = ctx->X[19];
        if (IsButtonHeld(0x2000)) {
            *reinterpret_cast<uint32_t*>(x19 + 0x1a8) = 0;
        }
    }
};

void mod_init() {
    ReadMegaGaugeHook::InstallAtOffset(0x00181558);
    WriteMegaGaugeHook::InstallAtOffset(0x00200484);
}
