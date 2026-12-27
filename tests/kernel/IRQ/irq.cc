#include "Kernel/IRQ/Irq.hh"
#include "Platform/Board.hh"
#include "Checks.hpp"

namespace {

void dummyHandler() noexcept { }

void testRejectBadIrq(tst::Checks &chk)
{
    chk.Check(!irq::Registry::Register(0, dummyHandler), "irq 0 rejected");
    chk.Check(!irq::Registry::Register(static_cast<uint16_t>(irq::Registry::S_MAX_IRQ + 1), dummyHandler),
              "irq above table rejected");
    chk.Check(!irq::Registry::Register(10, nullptr), "null handler rejected");
}

void testRegisterRoundtrip(tst::Checks &chk)
{
    constexpr uint16_t IRQ= 10; // QEMU virt UART0
    chk.Check(irq::Registry::Register(IRQ, dummyHandler), "register uart irq");
    chk.Check(irq::Registry::HasHandler(IRQ), "handler stored");
    irq::Registry::Unregister(IRQ);
    chk.Check(!irq::Registry::HasHandler(IRQ), "unregister clears handler");
}

void testVirtioIrqFitsTable(tst::Checks &chk)
{
    constexpr uint16_t IRQ= 1; // QEMU virt virtio-mmio
    chk.Check(irq::Registry::Register(IRQ, dummyHandler), "register virtio irq");
    chk.Check(irq::Registry::HasHandler(IRQ), "virtio irq in table");
    irq::Registry::Unregister(IRQ);
}

void testPciIrqFitsTable(tst::Checks &chk)
{
    constexpr uint16_t IRQ= 32; // QEMU virt first PCI IRQ; old trap table stopped at 31
    chk.Check(irq::Registry::Register(IRQ, dummyHandler), "register pci irq 32");
    chk.Check(irq::Registry::HasHandler(IRQ), "pci irq in table");
    irq::Registry::Unregister(IRQ);
}

} // namespace

int main()
{
    dts::board::BindIntc();

    tst::Checks chk;
    testRejectBadIrq(chk);
    testRegisterRoundtrip(chk);
    testVirtioIrqFitsTable(chk);
    testPciIrqFitsTable(chk);
    chk.Exit("Irq");
}
