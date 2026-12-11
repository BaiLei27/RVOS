#include "Drivers/Intc/Aplic.hh"
#include "Drivers/Intc/Clint.hh"
#include "Drivers/Intc/Plic.hh"
#include "Platform/DeviceTrees.hh"
#include "Platform/MemLayout.hh"

namespace dts::qemu {

namespace {

drv::intc::Plic g_plic { GET(NodeId::PLIC) };
drv::intc::Aplic g_aplic { GET(NodeId::APLIC_S) };
drv::intc::Clint g_clint { GET(NodeId::CLINT) };

} // namespace

NS16550A g_uart0 { GET(NodeId::UART0).base_,
                   static_cast<uint8_t>(GET(NodeId::UART0).irq_),
                   GET(NodeId::UART0).clockHz_ };

/**
 * Init the board external IRQ chip.
 * Default QEMU virt uses SiFive PLIC. For APLIC: point ActiveIntc() at g_aplic
 * and run QEMU with `-machine virt,aia=aplic`.
 */
void BindIntc() noexcept
{
    (void)g_clint.Init(); // optional; Sstc path does not need CLINT
    (void)g_plic.Init();
}

drv::intc::Plic &ActiveIntc() noexcept
{
    return g_plic;
}

drv::intc::Plic &PlicDev() noexcept { return g_plic; }
drv::intc::Aplic &AplicDev() noexcept { return g_aplic; }
drv::intc::Clint &ClintDev() noexcept { return g_clint; }

} // namespace dts::qemu
