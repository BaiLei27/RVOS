#include "CSR/CSRManager.hh"
#include "Device/Console.hpp"
#include "Drivers/Intc/Plic.hh"
#include "Kernel/IRQ/Irq.hh"
#include "Platform/Board.hh"

namespace irq {

bool Registry::isValidIrq(uint16_t irq)
{
    if(0 == irq || irq > S_MAX_IRQ) return false;

    return irq <= dts::board::ActiveIntc().MaxIRQ();
}

bool Registry::Register(uint16_t irq, handler_u pHandler)
{
    if(!isValidIrq(irq) || !pHandler) return false;

    g_Handlers[irq]= pHandler;
    return true;
}

void Registry::Unregister(uint16_t irq)
{
    if(!isValidIrq(irq)) return;

    Disable(irq);
    g_Handlers[irq]= nullptr;
}

bool Registry::Enable(uint16_t irq, uint32_t priority)
{
    if(!isValidIrq(irq) || !g_Handlers[irq]) return false;

    dts::board::ActiveIntc().Enable(csr::Manager::CPUid(), irq, priority);

    return true;
}

void Registry::Disable(uint16_t irq)
{
    if(!isValidIrq(irq)) return;

    dts::board::ActiveIntc().Disable(csr::Manager::CPUid(), irq);
}

bool Registry::Request(uint16_t irq, handler_u pHandler, uint32_t priority)
{
    if(!Register(irq, pHandler)) return false;

    return Enable(irq, priority);
}

void Registry::Handle(uint32_t hart) noexcept
{
    auto &intc        = dts::board::ActiveIntc();
    const uint32_t IRQ= intc.Claim(hart);
    if(0 == IRQ) return;

    if(IRQ <= S_MAX_IRQ && g_Handlers[IRQ]) {
        g_Handlers[IRQ]();
    } else {
        dev::Console::Instance().Printk("IRQ: unhandled ", intc.Name(), " irq=", dev::DEC(IRQ), '\n'); // NOLINT
    }

    intc.Complete(hart, IRQ);
}

bool Registry::HasHandler(uint16_t irq)
{
    return isValidIrq(irq) && nullptr != g_Handlers[irq];
}

} // namespace irq
