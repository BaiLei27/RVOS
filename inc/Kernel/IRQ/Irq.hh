/**
 * @file Irq.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief External IRQ registry: handler table plus INTC enable/disable.
 *
 * Trap forwards supervisor-external to Handle(), which claims, dispatches and
 * completes. New devices only Register/Request a handler. The table is one
 * kernel-wide static array, matching xv6 claim/complete and Zephyr irq_connect.
 *
 * @version 0.1
 * @ref xv6 plic claim/complete, Zephyr irq_connect / irq_enable
 * @date 26-12-27
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <array>
#include <cstdint>

namespace irq {

/// ISR-safe callback: no heap, no blocking.
using handler_u= void (*)() noexcept;

/// External-IRQ table over the board INTC (PLIC today).
class Registry {
public:
    /// Highest IRQ number the table can hold (QEMU virt PLIC `riscv,ndev`).
    static constexpr uint16_t S_MAX_IRQ= 95;

private:
    static inline std::array<handler_u, S_MAX_IRQ + 1> g_Handlers {};

public:
    /// Store `pHandler` for `irq`. irq 0 and irq > min(S_MAX_IRQ, chip MaxIRQ) fail.
    [[nodiscard]] static bool Register(uint16_t irq, handler_u pHandler);

    /// Drop the handler and mask the line on this hart.
    static void Unregister(uint16_t irq);

    /// Unmask `irq` on this hart. The handler should already be registered.
    [[nodiscard]] static bool Enable(uint16_t irq, uint32_t priority= 1);

    /// Mask `irq` on this hart; the handler stays registered.
    static void Disable(uint16_t irq);

    /// Register and enable in one step; typical bring-up for a new device.
    [[nodiscard]] static bool Request(uint16_t irq, handler_u pHandler, uint32_t priority= 1);

    /// Claim / dispatch / complete one external interrupt on `hart`.
    static void Handle(uint16_t hart) noexcept;

    static bool HasHandler(uint16_t irq);

private:
    static bool isValidIrq(uint16_t irq);
};

} // namespace irq
