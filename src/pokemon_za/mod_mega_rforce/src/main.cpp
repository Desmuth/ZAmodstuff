#include <nn/hid.h>
#include <cstdint>

static bool gFreezeMax = false;
static bool gNpadInited = false;

static uint64_t PollButtons() {
    if (!gNpadInited) {
        nn::hid::InitializeNpad();
        gNpadInited = true;
    }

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

// Called via `bl` from main @ 0x00200484 (replaces: str s1, [x19, #0x1a8])
// In PokeZ-ARecomp's lifted ABI, x19 is saved/passed or read directly from caller frame;
// we also accept (uintptr_t x19, float s1) when called via a tiny register-forwarding shim!
extern "C" void MegaGaugeUpdate(uintptr_t x19, float s1) {
    uint64_t btns = PollButtons();
    if (btns & 0x80) {        // R shoulder button -> max & freeze
        gFreezeMax = true;
    } else if (btns & 0x40) { // L shoulder button -> zero & unfreeze
        gFreezeMax = false;
        *reinterpret_cast<float*>(x19 + 0x1a8) = 0.0f;
        return;
    }

    if (gFreezeMax) {
        float maxGauge = *reinterpret_cast<float*>(x19 + 0x1ac);
        *reinterpret_cast<float*>(x19 + 0x1a8) = maxGauge;
    } else {
        *reinterpret_cast<float*>(x19 + 0x1a8) = s1;
    }
}

void mod_init() {
}
