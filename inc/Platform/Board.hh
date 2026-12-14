/**
 * @file Board.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Board bring-up contract (board-independent).
 *
 * Compile-time board selection (-DRVOS_BOARD=...) supplies:
 *   - the device-node table (DT facts only)
 *   - lazy driver instances behind abstract Serial / INTC types
 *   - registry registration and INTC bind
 *
 * Not a console: kernel/trap I/O goes through dev::Console after SetConsole().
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

class Serial; // UART-class driver base (board picks the concrete IP).
class Plic;   // External IRQ chips.
class Aplic;
class Clint;

namespace dev {
class Manager; // Device registry; fwd-declared to keep this header light.
class Handle;  // Type-erased device port (see Device/DevHandle.hpp).
} // namespace dev

namespace dts::board {

/// The board's device-node table (compile-time facts).
[[nodiscard]] std::span<const Node> Nodes();

/// Board device instances (lazy accessors; construct on first use).
Serial &Uart0();
Plic &Plic0();
Aplic &Aplic0();
Clint &Clint0();

/// Board-selected external IRQ chip.
Plic &ActiveIntc();

/// Init the board external IRQ chip(s).
void BindIntc();

/// Register every board device with the registry; returns 0 on success.
int RegisterDevices(dev::Manager &mgr);

/// Type-erased handle to the board console UART; no name lookup involved.
[[nodiscard]] dev::Handle UartHandle();

} // namespace dts::board
