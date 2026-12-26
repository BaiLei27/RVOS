#include "MMIO/MMIO.hpp"
#include "Drivers/Intc/Plic.hh"

namespace drv {

Plic::Plic(const dts::Node &node)
    : Base_(node.base_)
{
}

int Plic::Init()
{
    if(HasInit_) {
        return 0;
    }
    if(0U == Base_) {
        return -1;
    }
    HasInit_= true;
    return 0;
}

void Plic::Deinit()
{
    HasInit_= false;
}

std::string_view Plic::Name()
{
    return "plic0";
}

uint32_t Plic::sContext(uint32_t hart)
{
    // QEMU virt: context 2*hart is M-mode, 2*hart+1 is S-mode.
    return 2U * hart + 1U;
}

uintptr_t Plic::priorityAddr(uint16_t irq) const
{
    return Base_ + S_PRIORITY_BASE + S_PRIORITY_PER_ID * irq;
}

uintptr_t Plic::enableAddr(uint32_t hart, uint16_t irq) const
{
    const uint32_t CTX= sContext(hart);
    return Base_ + S_CONTEXT_ENABLE_BASE + S_CONTEXT_ENABLE_SIZE * CTX + 4U * (irq / 32U);
}

uintptr_t Plic::thresholdAddr(uint32_t hart) const
{
    return Base_ + S_CONTEXT_BASE + S_CONTEXT_SIZE * sContext(hart) + S_CONTEXT_THRESHOLD;
}

uintptr_t Plic::claimAddr(uint32_t hart) const
{
    return Base_ + S_CONTEXT_BASE + S_CONTEXT_SIZE * sContext(hart) + S_CONTEXT_CLAIM;
}

void Plic::InitHart(uint32_t hart)
{
    mmio::Write(thresholdAddr(hart), 0U);
}

void Plic::Enable(uint32_t hart, uint16_t irq, uint32_t priority)
{
    if(0U == irq || irq > MaxIRQ_) {
        return;
    }
    mmio::Write(priorityAddr(irq), priority);
    mmio::SetBits(enableAddr(hart, irq), 1U << (irq % 32U));
}

void Plic::Disable(uint32_t hart, uint16_t irq)
{
    if(0U == irq || irq > MaxIRQ_) {
        return;
    }
    mmio::ClearBits(enableAddr(hart, irq), 1U << (irq % 32U));
}

uint32_t Plic::Claim(uint32_t hart)
{
    return mmio::Read<uint32_t>(claimAddr(hart));
}

void Plic::Complete(uint32_t hart, uint16_t irq)
{
    mmio::Write(claimAddr(hart), irq);
}

uint32_t Plic::MaxIRQ() const { return MaxIRQ_; }

} // namespace drv
