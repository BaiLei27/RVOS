/**
 * @file Virt.cc
 * @brief QEMU virt board: implements the dts::board contract (lazy instances)
 */
#include "Drivers/Intc/Aplic.hh"
#include "Drivers/Intc/Clint.hh"
#include "Drivers/Intc/Plic.hh"
#include "Drivers/Serial/ns16550A.hh"
#include "Device/DevManager.hh"
#include "Platform/Board.hh"
#include "Platform/qemu/Virt.hh"

namespace dts::board {
namespace {

/// Concrete IP stays in this TU; Board.hh only exposes Serial&.
NS16550A &uart0Impl()
{
    static NS16550A s_uart { qemu::virt::G_NODES.BASE(qemu::virt::NodeId::UART0),
                             qemu::virt::G_NODES.IRQ(qemu::virt::NodeId::UART0),
                             qemu::virt::G_NODES.CLOCK(qemu::virt::NodeId::UART0) };
    return s_uart;
}

} // namespace

std::span<const Node> Nodes()
{
    return qemu::virt::G_NODES.ALL();
}

Serial &Uart0()
{
    return uart0Impl();
}

Plic &Plic0()
{
    static Plic s_plic { qemu::virt::G_NODES.GET(qemu::virt::NodeId::PLIC) };
    return s_plic;
}

Aplic &Aplic0()
{
    static Aplic s_aplic { qemu::virt::G_NODES.GET(qemu::virt::NodeId::APLIC_S) };
    return s_aplic;
}

Clint &Clint0()
{
    static Clint s_clint { qemu::virt::G_NODES.GET(qemu::virt::NodeId::CLINT) };
    return s_clint;
}

Plic &ActiveIntc()
{
    return Plic0();
}

void BindIntc()
{
    (void)Clint0().Init(); // optional; Sstc path does not need CLINT
    (void)Plic0().Init();
}

int RegisterDevices(dev::Manager &mgr)
{
    return mgr.Register(dev::Handle { uart0Impl() });
}

} // namespace dts::board
