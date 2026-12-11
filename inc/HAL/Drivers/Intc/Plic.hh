/**
 * @file Plic.hh
 * @brief SiFive PLIC driver (QEMU virt default external IRQ chip)
 * Ref: Zephyr intc_plic.c, Linux irq-sifive-plic.c
 *
 * Named register map + mmio::Read32/Write32 (sys_read32 / readl).
 */
#pragma once

#include <cstdint>
#include <string_view>

#include "Platform/DeviceTrees.hh"

namespace drv::intc {

class Plic {
public:
    explicit Plic(const dts::Node &node) noexcept;

    int Init() noexcept;
    void Deinit() noexcept;
    [[nodiscard]] std::string_view Name() const noexcept;

    void InitHart(uint64_t hart) noexcept;
    void Enable(uint64_t hart, uint16_t irq, uint32_t priority= 1U) noexcept;
    void Disable(uint64_t hart, uint16_t irq) noexcept;
    [[nodiscard]] uint32_t Claim(uint64_t hart) noexcept;
    void Complete(uint64_t hart, uint16_t irq) noexcept;
    [[nodiscard]] uint32_t MaxIRQ() const noexcept { return MaxIRQ_; }

private:
    // Linux irq-sifive-plic.c / Zephyr intc_plic.c register map.
    static constexpr uint32_t S_PRIORITY_BASE      = 0x000000U;
    static constexpr uint32_t S_PRIORITY_PER_ID    = 4U;
    static constexpr uint32_t S_CONTEXT_ENABLE_BASE= 0x002000U;
    static constexpr uint32_t S_CONTEXT_ENABLE_SIZE= 0x80U;
    static constexpr uint32_t S_CONTEXT_BASE       = 0x200000U;
    static constexpr uint32_t S_CONTEXT_SIZE       = 0x1000U;
    static constexpr uint32_t S_CONTEXT_THRESHOLD  = 0x00U;
    static constexpr uint32_t S_CONTEXT_CLAIM      = 0x04U;

    [[nodiscard]] static uint32_t sContext(uint64_t hart) noexcept;
    [[nodiscard]] uintptr_t priorityAddr(uint16_t irq) const noexcept;
    [[nodiscard]] uintptr_t enableAddr(uint64_t hart, uint16_t irq) const noexcept;
    [[nodiscard]] uintptr_t thresholdAddr(uint64_t hart) const noexcept;
    [[nodiscard]] uintptr_t claimAddr(uint64_t hart) const noexcept;

    uintptr_t Base_ {};
    uint32_t MaxIRQ_ { 31U };
    bool HasInit_ {};
};

} // namespace drv::intc
