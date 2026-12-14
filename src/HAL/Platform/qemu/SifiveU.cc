/**
 * @file SifiveU.cc
 * @brief QEMU sifive_u board: implements the dts::board contract (lazy instances)
 *
 * sifive_u has no APLIC and no virtio; Aplic0() returns an inert instance whose
 * Init() fails on base 0, so the contract stays uniform across boards.
 */
#include "Drivers/Intc/Aplic.hh"
#include "Drivers/Intc/Clint.hh"
#include "Drivers/Intc/Plic.hh"
#include "Drivers/Serial/ns16550A.hh"
#include "Device/DevManager.hh"
#include "Platform/Board.hh"
#include "Platform/qemu/SifiveU.hh"

namespace dts::board {
namespace {

NS16550A &uart0Impl()
{
    static NS16550A s_uart { sifive::u::G_NODES.BASE(sifive::u::NodeId::UART0),
                             sifive::u::G_NODES.IRQ(sifive::u::NodeId::UART0),
                             sifive::u::G_NODES.CLOCK(sifive::u::NodeId::UART0) };
    return s_uart;
}

} // namespace

std::span<const Node> Nodes()
{
    return sifive::u::G_NODES.ALL();
}

Serial &Uart0()
{
    return uart0Impl();
}

Plic &Plic0()
{
    static Plic s_plic { sifive::u::G_NODES.GET(sifive::u::NodeId::PLIC) };
    return s_plic;
}

Aplic &Aplic0()
{
    static Aplic s_aplic { Node {} }; // base 0: Init() fails, never touched.
    return s_aplic;
}

Clint &Clint0()
{
    static Clint s_clint { sifive::u::G_NODES.GET(sifive::u::NodeId::CLINT) };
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
