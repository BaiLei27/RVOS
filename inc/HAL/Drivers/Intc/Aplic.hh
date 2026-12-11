/**
 * @file Aplic.hh
 * @brief AIA APLIC direct-delivery driver (QEMU: -machine virt,aia=aplic)
 * Ref: RISC-V AIA AdvPLIC, Linux irq-riscv-aplic-direct.c
 *
 * Named register map + mmio::Read32/Write32 (sys_read32 / readl).
 */
#pragma once

#include <cstdint>
#include <string_view>

#include "Platform/DeviceTrees.hh"

namespace drv::intc {

class Aplic {
public:
    explicit Aplic(const dts::Node &node);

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
    static constexpr uint32_t S_DOMAINCFG     = 0x0000U;
    static constexpr uint32_t S_SOURCECFG     = 0x0004U;
    static constexpr uint32_t S_SETIE_BASE    = 0x1E00U;
    static constexpr uint32_t S_CLRIE_BASE    = 0x1F00U;
    static constexpr uint32_t S_TARGET_BASE   = 0x3004U;
    static constexpr uint32_t S_IDC_BASE      = 0x4000U;
    static constexpr uint32_t S_IDC_SIZE      = 32U;
    static constexpr uint32_t S_IDC_IDELIVERY = 0x00U;
    static constexpr uint32_t S_IDC_ITHRESHOLD= 0x08U;
    static constexpr uint32_t S_IDC_CLAIMI    = 0x1CU;

    static constexpr uint32_t S_DOMAINCFG_IE     = 1U << 8;
    static constexpr uint32_t S_SOURCE_LEVEL_HIGH= 6U;
    static constexpr uint32_t S_IDC_TOPI_ID_SHIFT= 16U;
    static constexpr uint32_t S_TARGET_HART_SHIFT= 18U;

    [[nodiscard]] uintptr_t regAddr(uint32_t off) const noexcept;
    [[nodiscard]] uintptr_t idcAddr(uint64_t hart, uint32_t off) const noexcept;

    uintptr_t Base_ {};
    uint32_t MaxIRQ_ { 31U };
    bool HasInit_ {};
};

} // namespace drv::intc
