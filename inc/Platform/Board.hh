/**
 * @file Board.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Board bring-up contract (board-independent).
 *
 * Compile-time board selection (-DRVOS_BOARD=...) supplies:
 *   - the device-node table (DT facts only)
 *   - lazy driver instances behind abstract Serial / INTC types
 *   - INTC bind and system-console bind
 *
 * Not a console: kernel/trap I/O goes through dev::Console after BindConsole().
 * Upper layers must not depend on a concrete UART IP (e.g. NS16550A).
 *
 * @version 0.1
 * @ref
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include "Platform/DevTrees.hh"

namespace dev {
class Serial; // UART-class driver base (board picks the concrete IP).
} // namespace dev

namespace drv {
class Plic; // External IRQ chips.
class Aplic;
class Clint;
} // namespace drv

namespace dts::board {

/// The board's device-node table (compile-time facts).
[[nodiscard]] std::span<const Node> Nodes();

/// Board device instances (lazy accessors; construct on first use).
dev::Serial &Uart0();
drv::Plic &Plic0();
drv::Aplic &Aplic0();
drv::Clint &Clint0();

/// Board-selected external IRQ chip.
drv::Plic &ActiveIntc();

/// Init the board external IRQ chip(s).
void BindIntc();

/// Bind and init the board console UART; returns the driver Init() status.
int BindConsole();

} // namespace dts::board
