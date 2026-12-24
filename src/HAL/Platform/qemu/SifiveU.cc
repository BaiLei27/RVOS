#include "Device/Console.hpp"
#include "Drivers/Intc/Aplic.hh"
#include "Drivers/Intc/Clint.hh"
#include "Drivers/Intc/Plic.hh"
#include "Drivers/Serial/ns16550A.hh"
#include "Platform/Board.hh"
#include "Platform/qemu/SifiveU.hh"

namespace dts::board {
namespace {

    drv::NS16550A &uart0Impl()
    {
        static drv::NS16550A s_uart { sifive::u::G_NODES.BASE(sifive::u::NodeId::UART0),
                                      sifive::u::G_NODES.IRQ(sifive::u::NodeId::UART0),
                                      sifive::u::G_NODES.CLOCK(sifive::u::NodeId::UART0) };
        return s_uart;
    }

} // namespace

std::span<const Node> Nodes()
{
    return sifive::u::G_NODES.ALL();
}

dev::Serial &Uart0()
{
    return uart0Impl();
}

drv::Plic &Plic0()
{
    static drv::Plic s_plic { sifive::u::G_NODES.GET(sifive::u::NodeId::PLIC) };
    return s_plic;
}

drv::Aplic &Aplic0()
{
    static drv::Aplic s_aplic { Node {} }; // base 0: Init() fails, never touched.
    return s_aplic;
}

drv::Clint &Clint0()
{
    static drv::Clint s_clint { sifive::u::G_NODES.GET(sifive::u::NodeId::CLINT) };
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
