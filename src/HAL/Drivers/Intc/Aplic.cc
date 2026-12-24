#include "Drivers/Intc/Aplic.hh"

#include "MMIO/MMIO.hpp"

namespace drv {

Aplic::Aplic(const dts::Node &node): Base_(node.base_) { }

uintptr_t Aplic::regAddr(uint32_t off) const
{
    return Base_ + off;
}

uintptr_t Aplic::idcAddr(uint32_t hart, uint32_t off) const
{
    return Base_ + S_IDC_BASE + hart * S_IDC_SIZE + off;
}

int Aplic::Init()
{
    if(HasInit_) {
        return 0;
    }
    if(0U == Base_) {
        return -1;
    }
    mmio::Write(regAddr(S_DOMAINCFG), S_DOMAINCFG_IE); // direct mode (DM=0) + IE
    HasInit_= true;
    return 0;
}

void Aplic::Deinit()
{
    if(HasInit_) {
        mmio::Write(regAddr(S_DOMAINCFG), 0U);
    }
    HasInit_= false;
}

std::string_view Aplic::Name()
{
    return "aplic0";
}

void Aplic::InitHart(uint32_t hart)
{
    mmio::Write(idcAddr(hart, S_IDC_ITHRESHOLD), 0U);
    mmio::Write(idcAddr(hart, S_IDC_IDELIVERY), 1U);
}

void Aplic::Enable(uint32_t hart, uint16_t irq, uint32_t priority)
{
    if(0U == irq || irq > MaxIRQ_) {
        return;
    }
    mmio::Write(regAddr(S_SOURCECFG + 4U * (irq - 1U)), S_SOURCE_LEVEL_HIGH);
    mmio::Write(regAddr(S_TARGET_BASE + 4U * (irq - 1U)), (hart << S_TARGET_HART_SHIFT) | (priority & 0xFFU));
    mmio::SetBits(regAddr(S_SETIE_BASE) + 4U * (irq / 32U), 1U << (irq % 32U));
}

void Aplic::Disable(uint32_t hart, uint16_t irq)
{
    // hart;
    if(0U == irq || irq > MaxIRQ_) {
        return;
    }
    // CLRIE is write-1-to-clear; only the written word matters.
    mmio::Write(regAddr(S_CLRIE_BASE) + 4U * (irq / 32U), 1U << (irq % 32U));
}

uint32_t Aplic::Claim(uint32_t hart)
{
    return mmio::Read<uint32_t>(idcAddr(hart, S_IDC_CLAIMI)) >> S_IDC_TOPI_ID_SHIFT;
}

void Aplic::Complete(uint32_t hart, uint16_t irq)
{
    // hart;
    // irq;
    //  Direct-mode APLIC completes on CLAIMI read.
}

uint32_t Aplic::MaxIRQ() const { return MaxIRQ_; }

} // namespace drv
