#include "Drivers/Intc/Aplic.hh"

#include "MMIO/MMIO.hpp"

namespace drv::intc {

Aplic::Aplic(const dts::Node &node): Base_(node.base_) { }

uintptr_t Aplic::regAddr(uint32_t off) const noexcept
{
    return Base_ + off;
}

uintptr_t Aplic::idcAddr(uint64_t hart, uint32_t off) const noexcept
{
    return Base_ + S_IDC_BASE + static_cast<uint32_t>(hart) * S_IDC_SIZE + off;
}

int Aplic::Init() noexcept
{
    if(HasInit_) {
        return 0;
    }
    if(0U == Base_) {
        return -1;
    }
    mmio::Write32(regAddr(S_DOMAINCFG), S_DOMAINCFG_IE); // direct mode (DM=0) + IE
    HasInit_= true;
    return 0;
}

void Aplic::Deinit() noexcept
{
    if(HasInit_) {
        mmio::Write32(regAddr(S_DOMAINCFG), 0U);
    }
    HasInit_= false;
}

std::string_view Aplic::Name() const noexcept
{
    return "aplic0";
}

void Aplic::InitHart(uint64_t hart) noexcept
{
    mmio::Write32(idcAddr(hart, S_IDC_ITHRESHOLD), 0U);
    mmio::Write32(idcAddr(hart, S_IDC_IDELIVERY), 1U);
}

void Aplic::Enable(uint64_t hart, uint16_t irq, uint32_t priority) noexcept
{
    if(0U == irq || irq > MaxIRQ_) {
        return;
    }
    mmio::Write32(regAddr(S_SOURCECFG + 4U * (irq - 1U)), S_SOURCE_LEVEL_HIGH);
    mmio::Write32(regAddr(S_TARGET_BASE + 4U * (irq - 1U)),
                  (static_cast<uint32_t>(hart) << S_TARGET_HART_SHIFT) | (priority & 0xFFU));
    mmio::SetBits32(regAddr(S_SETIE_BASE) + 4U * (irq / 32U), 1U << (irq % 32U));
}

void Aplic::Disable(uint64_t hart, uint16_t irq) noexcept
{
    // (void)hart;
    if(0U == irq || irq > MaxIRQ_) {
        return;
    }
    // CLRIE is write-1-to-clear; only the written word matters.
    mmio::Write32(regAddr(S_CLRIE_BASE) + 4U * (irq / 32U), 1U << (irq % 32U));
}

uint32_t Aplic::Claim(uint64_t hart) noexcept
{
    return mmio::Read32(idcAddr(hart, S_IDC_CLAIMI)) >> S_IDC_TOPI_ID_SHIFT;
}

void Aplic::Complete(uint64_t hart, uint16_t irq) noexcept
{
    // (void)hart;
    // (void)irq;
    // Direct-mode APLIC completes on CLAIMI read.
}

} // namespace drv::intc
