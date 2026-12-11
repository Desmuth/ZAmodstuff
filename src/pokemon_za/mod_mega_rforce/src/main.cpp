#include <cstdint>

extern "C" void MegaGaugeUpdateImpl(uintptr_t x19, float s1);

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

extern "C" void MegaGaugeUpdateImpl(uintptr_t x19, float s1) {
    float current = *reinterpret_cast<float*>(x19 + 0x1a8);
    if (s1 > current) {
        float maxGauge = *reinterpret_cast<float*>(x19 + 0x1ac);
        *reinterpret_cast<float*>(x19 + 0x1a8) = maxGauge;
    } else {
        *reinterpret_cast<float*>(x19 + 0x1a8) = s1;
    }
}

void mod_init() {
}
