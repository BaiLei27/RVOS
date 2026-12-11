#include "Drivers/Intc/Plic.hh"

#include "MMIO/MMIO.hpp"

namespace drv::intc {

Plic::Plic(const dts::Node &node) noexcept
    : Base_(node.base_)
{
}

int Plic::Init() noexcept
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

void Plic::Deinit() noexcept
{
    HasInit_= false;
}

std::string_view Plic::Name() const noexcept
{
    return "plic0";
}

uint32_t Plic::sContext(uint64_t hart) noexcept
{
    // QEMU virt: context 2*hart is M-mode, 2*hart+1 is S-mode.
    return static_cast<uint32_t>(2U * hart + 1U);
}

uintptr_t Plic::priorityAddr(uint16_t irq) const noexcept
{
    return Base_ + S_PRIORITY_BASE + S_PRIORITY_PER_ID * irq;
}

uintptr_t Plic::enableAddr(uint64_t hart, uint16_t irq) const noexcept
{
    const uint32_t CTX= sContext(hart);
    return Base_ + S_CONTEXT_ENABLE_BASE + S_CONTEXT_ENABLE_SIZE * CTX + 4U * (irq / 32U);
}

uintptr_t Plic::thresholdAddr(uint64_t hart) const noexcept
{
    return Base_ + S_CONTEXT_BASE + S_CONTEXT_SIZE * sContext(hart) + S_CONTEXT_THRESHOLD;
}

uintptr_t Plic::claimAddr(uint64_t hart) const noexcept
{
    return Base_ + S_CONTEXT_BASE + S_CONTEXT_SIZE * sContext(hart) + S_CONTEXT_CLAIM;
}

void Plic::InitHart(uint64_t hart) noexcept
{
    mmio::Write32(thresholdAddr(hart), 0U);
}

void Plic::Enable(uint64_t hart, uint16_t irq, uint32_t priority) noexcept
{
    if(0U == irq || irq > MaxIRQ_) {
        return;
    }
    mmio::Write32(priorityAddr(irq), priority);
    mmio::SetBits32(enableAddr(hart, irq), 1U << (irq % 32U));
}

void Plic::Disable(uint64_t hart, uint16_t irq) noexcept
{
    if(0U == irq || irq > MaxIRQ_) {
        return;
    }
    mmio::ClearBits32(enableAddr(hart, irq), 1U << (irq % 32U));
}

uint32_t Plic::Claim(uint64_t hart) noexcept
{
    return mmio::Read32(claimAddr(hart));
}

void Plic::Complete(uint64_t hart, uint16_t irq) noexcept
{
    mmio::Write32(claimAddr(hart), irq);
}

} // namespace drv::intc
