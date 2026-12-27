/**
 * @file Aplic.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief AIA APLIC direct-delivery driver (QEMU: -machine virt,aia=aplic).
 *
 * Named register map + mmio::Read/Write (sys_read32 / readl).
 *
 * @version 0.1
 * @ref RISC-V AIA AdvPLIC, Linux irq-riscv-aplic-direct.c
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include "Platform/DevTrees.hh"

namespace drv {

class Aplic {
private:
    static constexpr uint32_t S_DOMAINCFG     = 0x0000;
    static constexpr uint32_t S_SOURCECFG     = 0x0004;
    static constexpr uint32_t S_SETIE_BASE    = 0x1E00;
    static constexpr uint32_t S_CLRIE_BASE    = 0x1F00;
    static constexpr uint32_t S_TARGET_BASE   = 0x3004;
    static constexpr uint32_t S_IDC_BASE      = 0x4000;
    static constexpr uint32_t S_IDC_SIZE      = 32;
    static constexpr uint32_t S_IDC_IDELIVERY = 0x00;
    static constexpr uint32_t S_IDC_ITHRESHOLD= 0x08;
    static constexpr uint32_t S_IDC_CLAIMI    = 0x1C;

    static constexpr uint32_t S_DOMAINCFG_IE     = 1 << 8;
    static constexpr uint32_t S_SOURCE_LEVEL_HIGH= 6;
    static constexpr uint32_t S_IDC_TOPI_ID_SHIFT= 16;
    static constexpr uint32_t S_TARGET_HART_SHIFT= 18;

    uintptr_t Base_ {};
    uint32_t MaxIRQ_ { 95 }; // match QEMU virt PLIC source count
    bool HasInit_ {};

public:
    explicit Aplic(const dts::Node &node);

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
    [[nodiscard]] uintptr_t regAddr(uint32_t off) const;
    [[nodiscard]] uintptr_t idcAddr(uint32_t hart, uint32_t off) const;
};

} // namespace drv
