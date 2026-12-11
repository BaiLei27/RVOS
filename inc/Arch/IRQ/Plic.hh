/**
 * @file Plic.hh
 * @brief Minimal SiFive-style PLIC for QEMU virt (S-mode context)
 */
#pragma once

#include <cstdint>

namespace arch::irq {

class Plic {
public:
    static constexpr uintptr_t G_BASE = 0x0c000000UL;
    static constexpr uint32_t G_MAX_IRQ= 31U; // enough for UART0=10 on virt

    /** Set S-mode threshold to 0 for the current hart. */
    static void InitHart() noexcept;

    static void Enable(uint32_t irq, uint32_t priority= 1U) noexcept;
    static void Disable(uint32_t irq) noexcept;

    [[nodiscard]] static uint32_t Claim() noexcept;
    static void Complete(uint32_t irq) noexcept;

private:
    [[nodiscard]] static uint32_t sContext() noexcept;
    [[nodiscard]] static volatile uint32_t *priorityReg(uint32_t irq) noexcept;
    [[nodiscard]] static volatile uint32_t *enableReg(uint32_t irq) noexcept;
    [[nodiscard]] static volatile uint32_t *thresholdReg() noexcept;
    [[nodiscard]] static volatile uint32_t *claimReg() noexcept;
};

} // namespace arch::irq
