#include "Platform/MemLayout.hh"

namespace dts::qemu {

NS16550A g_uart0 { G_UART0_BASE, G_UART0_IRQ, G_UART0_CLOCK_HZ };

} // namespace dts::qemu
