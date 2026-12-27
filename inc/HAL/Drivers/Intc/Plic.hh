/**
 * @file Plic.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief SiFive PLIC driver (QEMU virt default external IRQ chip).
 *
 * Named register map + mmio::Read/Write (sys_read32 / readl).
 *
 * @version 0.1
 * @ref Zephyr intc_plic.c, Linux irq-sifive-plic.c
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include "Platform/DevTrees.hh"

namespace drv {

class Plic {
private:
    // Linux irq-sifive-plic.c / Zephyr intc_plic.c register map.
    static constexpr uint32_t S_PRIORITY_BASE      = 0x000000;
    static constexpr uint32_t S_PRIORITY_PER_ID    = 4;
    static constexpr uint32_t S_CONTEXT_ENABLE_BASE= 0x002000;
    static constexpr uint32_t S_CONTEXT_ENABLE_SIZE= 0x80;
    static constexpr uint32_t S_CONTEXT_BASE       = 0x200000;
    static constexpr uint32_t S_CONTEXT_SIZE       = 0x1000;
    static constexpr uint32_t S_CONTEXT_THRESHOLD  = 0x00;
    static constexpr uint32_t S_CONTEXT_CLAIM      = 0x04;

    uintptr_t Base_ {};
    uint32_t MaxIRQ_ { 95 }; // QEMU virt PLIC riscv,ndev
    bool HasInit_ {};

public:
    explicit Plic(const dts::Node &node);

public:
    int Init();
    void Deinit();
    [[nodiscard]] static std::string_view Name();

    void InitHart(uint32_t hart);
    void Enable(uint32_t hart, uint32_t irq, uint32_t priority= 1);
    void Disable(uint32_t hart, uint32_t irq);
    [[nodiscard]] uint32_t Claim(uint32_t hart);
    void Complete(uint32_t hart, uint32_t irq);

    [[nodiscard]] uint32_t MaxIRQ() const;

private:
    [[nodiscard]] static uint32_t sContext(uint32_t hart);
    [[nodiscard]] uintptr_t priorityAddr(uint16_t irq) const;
    [[nodiscard]] uintptr_t enableAddr(uint32_t hart, uint32_t irq) const;
    [[nodiscard]] uintptr_t thresholdAddr(uint32_t hart) const;
    [[nodiscard]] uintptr_t claimAddr(uint32_t hart) const;
};

} // namespace drv
