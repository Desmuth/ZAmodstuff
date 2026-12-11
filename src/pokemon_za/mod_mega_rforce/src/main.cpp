#include <nn/hid.h>
#include <cstdint>

static bool gFreezeMax = false;
static bool gNpadInited = false;

extern "C" void MegaGaugeUpdateImpl(uintptr_t x19, float s1) {
    if (!gNpadInited) {
        nn::hid::InitializeNpad();
        gNpadInited = true;
    }

    uint64_t btns = 0;
    nn::hid::NpadFullKeyState pro[1]{};
    nn::hid::NpadJoyDualState dual[1]{};
    nn::hid::NpadHandheldState handheld[1]{};

    nn::hid::GetNpadStates(pro, 1, 0);
    btns |= *reinterpret_cast<const uint64_t*>(&pro[0].mButtons);

    nn::hid::GetNpadStates(dual, 1, 0);
    btns |= *reinterpret_cast<const uint64_t*>(&dual[0].mButtons);

    nn::hid::GetNpadStates(handheld, 1, 0x20);
    btns |= *reinterpret_cast<const uint64_t*>(&handheld[0].mButtons);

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

extern "C" __attribute__((naked)) void MegaGaugeEntry() {
    asm volatile(
        "stp x29, x30, [sp, #-16]!\n"
        "mov x0, x19\n"
        "fmov s0, s1\n"
        "bl MegaGaugeUpdateImpl\n"
        "ldp x29, x30, [sp], #16\n"
        "ret\n"
    );
}

void mod_init() {
}
