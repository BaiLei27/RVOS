/**
 * @file MemLayout.hh
 * @brief QEMU virt board-local names for dts::qemu nodes
 */
#pragma once

#include <cstdint>

#include "Drivers/Intc/Plic.hh"
#include "Drivers/Serial/ns16550A.hh"
#include "Platform/DeviceTrees.hh"

namespace dts::qemu {

inline constexpr uintptr_t G_PLIC_BASE  = GET(NodeId::PLIC).base_;
inline constexpr uintptr_t G_APLIC_S_BASE= GET(NodeId::APLIC_S).base_;
inline constexpr uintptr_t G_CLINT_BASE = GET(NodeId::CLINT).base_;
inline constexpr uintptr_t G_UART0_BASE = GET(NodeId::UART0).base_;
inline constexpr uint32_t G_UART0_SIZE  = GET(NodeId::UART0).size_;
inline constexpr uint32_t G_UART0_CLOCK_HZ= GET(NodeId::UART0).clockHz_;

extern NS16550A g_uart0;

void BindIntc() noexcept;

/** Board-selected external IRQ chip (QEMU virt default: PLIC). */
drv::intc::Plic &ActiveIntc() noexcept;

} // namespace dts::qemu
