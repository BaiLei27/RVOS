#include "Device/Console.hpp"
#include "Drivers/Intc/Aplic.hh"
#include "Drivers/Intc/Clint.hh"
#include "Drivers/Intc/Plic.hh"
#include "Drivers/Serial/ns16550A.hh"
#include "Platform/Board.hh"
#include "Platform/qemu/Virt.hh"

namespace dts::board {
namespace {

    /// Concrete IP stays in this TU; Board.hh only exposes Serial&.
    drv::NS16550A &uart0Impl()
    {
        static drv::NS16550A s_uart { qemu::virt::G_NODES.BASE(qemu::virt::NodeId::UART0),
                                      qemu::virt::G_NODES.IRQ(qemu::virt::NodeId::UART0),
                                      qemu::virt::G_NODES.CLOCK(qemu::virt::NodeId::UART0) };
        return s_uart;
    }

} // namespace

std::span<const Node> Nodes()
{
    return qemu::virt::G_NODES.ALL();
}

dev::Serial &Uart0()
{
    return uart0Impl();
}

drv::Plic &Plic0()
{
    static drv::Plic s_plic { qemu::virt::G_NODES.GET(qemu::virt::NodeId::PLIC) };
    return s_plic;
}

drv::Aplic &Aplic0()
{
    static drv::Aplic s_aplic { qemu::virt::G_NODES.GET(qemu::virt::NodeId::APLIC_S) };
    return s_aplic;
}

drv::Clint &Clint0()
{
    static drv::Clint s_clint { qemu::virt::G_NODES.GET(qemu::virt::NodeId::CLINT) };
    return s_clint;
}

drv::Plic &ActiveIntc()
{
    return Plic0();
}

void BindIntc()
{
    Clint0().Init(); // optional; Sstc path does not need CLINT
    Plic0().Init();
}

int BindConsole()
{
    drv::NS16550A &uart= uart0Impl();
    dev::Console::Instance().Bind(uart); // bind first: panics during Init still print
    return uart.Init();
}

} // namespace dts::board
