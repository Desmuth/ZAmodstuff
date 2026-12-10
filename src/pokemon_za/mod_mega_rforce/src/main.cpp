#include <hk/hook/Trampoline.h>
#include <nn/hid.h>
#include <cstdint>

static bool gFreezeMax = false;

static uint64_t GetAllButtons() {
    uint64_t buttons = 0;

    nn::hid::NpadFullKeyState pro[1]{};
    nn::hid::NpadJoyDualState dual[1]{};
    nn::hid::NpadHandheldState handheld[1]{};

    nn::hid::GetNpadStates(pro, 1, 0);
    buttons |= *reinterpret_cast<const uint64_t*>(&pro[0].mButtons);

    nn::hid::GetNpadStates(dual, 1, 0);
    buttons |= *reinterpret_cast<const uint64_t*>(&dual[0].mButtons);

    nn::hid::GetNpadStates(handheld, 1, 0x20);
    buttons |= *reinterpret_cast<const uint64_t*>(&handheld[0].mButtons);

    return buttons;
}

static void UpdateToggleState() {
    uint64_t buttons = GetAllButtons();
    if (buttons & 0x80) {        // R shoulder button -> max & freeze
        gFreezeMax = true;
    } else if (buttons & 0x40) { // L shoulder button -> zero & unfreeze
        gFreezeMax = false;
    }
}

// Hook at 0x00181558 (replaces: ldr s0, [x19, #0x1a8])
HkTrampoline<void, uintptr_t> ReadMegaGaugeHook = hk::hook::trampoline([](uintptr_t x19) -> void {
    UpdateToggleState();
    if (gFreezeMax) {
        float maxGauge = *reinterpret_cast<float*>(x19 + 0x1ac);
        *reinterpret_cast<float*>(x19 + 0x1a8) = maxGauge;
    }
    ReadMegaGaugeHook.orig(x19);
});

// Hook at 0x00200484 (replaces: str s1, [x19, #0x1a8])
HkTrampoline<void, uintptr_t> WriteMegaGaugeHook = hk::hook::trampoline([](uintptr_t x19) -> void {
    WriteMegaGaugeHook.orig(x19);
    UpdateToggleState();
    if (gFreezeMax) {
        float maxGauge = *reinterpret_cast<float*>(x19 + 0x1ac);
        *reinterpret_cast<float*>(x19 + 0x1a8) = maxGauge;
    } else if (GetAllButtons() & 0x40) { // L shoulder button -> drain to 0
        *reinterpret_cast<uint32_t*>(x19 + 0x1a8) = 0;
    }
});

void mod_init() {
    ReadMegaGaugeHook.installAtMainOffset(0x00181558);
    WriteMegaGaugeHook.installAtMainOffset(0x00200484);
}

