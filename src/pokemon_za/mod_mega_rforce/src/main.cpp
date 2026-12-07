#include <hk/hook/Trampoline.h>
#include <nn/hid.h>
#include <cstdint>

static bool IsButtonHeld(uint64_t mask) {
    nn::hid::NpadFullKeyState pro[1]{};
    nn::hid::NpadHandheldState handheld[1]{};
    nn::hid::GetNpadStates(pro, 1, 0);
    nn::hid::GetNpadStates(handheld, 1, 0x20);
    uint64_t proButtons = *reinterpret_cast<const uint64_t*>(&pro[0].mButtons);
    uint64_t hhButtons = *reinterpret_cast<const uint64_t*>(&handheld[0].mButtons);
    return ((proButtons | hhButtons) & mask) != 0;
}

// Hook at 0x00181558 (replaces: ldr s0, [x19, #0x1a8])
// Hold R (0x80): copies max gauge ([x19 + 0x1ac]) into current gauge ([x19 + 0x1a8])
HkTrampoline<void, uintptr_t> ReadMegaGaugeHook = hk::hook::trampoline([](uintptr_t x19) -> void {
    if (IsButtonHeld(0x80)) {
        float maxGauge = *reinterpret_cast<float*>(x19 + 0x1ac);
        *reinterpret_cast<float*>(x19 + 0x1a8) = maxGauge;
    }
    ReadMegaGaugeHook.orig(x19);
});

// Hook at 0x00200484 (replaces: str s1, [x19, #0x1a8])
// Hold D-Pad Up (0x2000): zeroes gauge ([x19 + 0x1a8]) to undo Mega cleanly
HkTrampoline<void, uintptr_t> WriteMegaGaugeHook = hk::hook::trampoline([](uintptr_t x19) -> void {
    WriteMegaGaugeHook.orig(x19);
    if (IsButtonHeld(0x2000)) {
        *reinterpret_cast<uint32_t*>(x19 + 0x1a8) = 0;
    }
});

void mod_init() {
    ReadMegaGaugeHook.installAtMainOffset(0x00181558);
    WriteMegaGaugeHook.installAtMainOffset(0x00200484);
}
