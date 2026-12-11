#include <hk/hook/Trampoline.h>
#include <cstdint>

HkTrampoline<void> ReadMegaGaugeHook = hk::hook::trampoline([]() -> void {
    uintptr_t real_x19;
    asm volatile("mov %0, x19" : "=r"(real_x19));
    if (real_x19 != 0) {
        float maxGauge = *reinterpret_cast<float*>(real_x19 + 0x1ac);
        *reinterpret_cast<float*>(real_x19 + 0x1a8) = maxGauge;
    }
    ReadMegaGaugeHook.orig();
});

void mod_init() {
    ReadMegaGaugeHook.installAtMainOffset(0x00181558);
}
