#include "IRQ/Plic.hh"

#include "CSR/CSRManager.hh"

namespace arch::irq {

uint32_t Plic::sContext() noexcept
{
    // QEMU virt: context 2*hart is M-mode, 2*hart+1 is S-mode.
    return static_cast<uint32_t>(2U * csr::Manager::CPUid() + 1U);
}

volatile uint32_t *Plic::priorityReg(uint32_t irq) noexcept
{
    return reinterpret_cast<volatile uint32_t *>(G_BASE + 4U * irq);
}

volatile uint32_t *Plic::enableReg(uint32_t irq) noexcept
{
    const uint32_t CTX= sContext();
    return reinterpret_cast<volatile uint32_t *>(G_BASE + 0x2000U + 0x80U * CTX + 4U * (irq / 32U));
}

volatile uint32_t *Plic::thresholdReg() noexcept
{
    return reinterpret_cast<volatile uint32_t *>(G_BASE + 0x200000U + 0x1000U * sContext());
}

volatile uint32_t *Plic::claimReg() noexcept
{
    return reinterpret_cast<volatile uint32_t *>(G_BASE + 0x200004U + 0x1000U * sContext());
}

void Plic::InitHart() noexcept
{
    *thresholdReg()= 0U;
}

void Plic::Enable(uint32_t irq, uint32_t priority) noexcept
{
    if(0U == irq || irq > G_MAX_IRQ) {
        return;
    }
    *priorityReg(irq)= priority;
    *enableReg(irq)|= (1U << (irq % 32U));
}

void Plic::Disable(uint32_t irq) noexcept
{
    if(0U == irq || irq > G_MAX_IRQ) {
        return;
    }
    *enableReg(irq)&= ~(1U << (irq % 32U));
}

uint32_t Plic::Claim() noexcept
{
    return *claimReg();
}

void Plic::Complete(uint32_t irq) noexcept
{
    *claimReg()= irq;
}

} // namespace arch::irq
