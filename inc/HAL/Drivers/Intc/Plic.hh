/**
 * @file Plic.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief SiFive PLIC driver (QEMU virt default external IRQ chip).
 *
 * Named register map + mmio::Read32/Write32 (sys_read32 / readl).
 *
 * @version 0.1
 * @ref Zephyr intc_plic.c, Linux irq-sifive-plic.c
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include "Platform/DevTrees.hh"

class Plic {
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

    uintptr_t Base_ {};
    uint32_t MaxIRQ_ { 31U };
    bool HasInit_ {};

public:
    explicit Plic(const dts::Node &node);

public:
    int Init();
    void Deinit();
    [[nodiscard]] std::string_view Name() const;

    void InitHart(uint64_t hart);
    void Enable(uint64_t hart, uint16_t irq, uint32_t priority= 1U);
    void Disable(uint64_t hart, uint16_t irq);
    [[nodiscard]] uint32_t Claim(uint64_t hart);
    void Complete(uint64_t hart, uint16_t irq);

    [[nodiscard]] uint32_t MaxIRQ() const { return MaxIRQ_; }

private:
    [[nodiscard]] static uint32_t sContext(uint64_t hart);
    [[nodiscard]] uintptr_t priorityAddr(uint16_t irq) const;
    [[nodiscard]] uintptr_t enableAddr(uint64_t hart, uint16_t irq) const;
    [[nodiscard]] uintptr_t thresholdAddr(uint64_t hart) const;
    [[nodiscard]] uintptr_t claimAddr(uint64_t hart) const;
};
