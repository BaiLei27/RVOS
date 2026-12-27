/**
 * @file Trap.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Supervisor-mode trap handling (S-mode, direct stvec).
 *
 * A trap's CSR snapshot is a stack-local trap::Context, never a member: a task
 * may switch away inside a handler, so shared storage would let another task
 * clobber its sepc. Only the hook registry and the per-hart reschedule flag
 * are shared state.
 *
 * @version 0.2
 * @ref Zephyr z_riscv_exc_handle(esf), xv6 kerneltrap()
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "Trap/TrapFrame.hh"

namespace trap {

/// scause Exception Code when Interrupt=0 (Privileged ISA 1.13 Table).
enum class SyncException : uint8_t {
    INST_ADDR_MISALIGNED = 0,
    INST_ACCESS_FAULT    = 1,
    ILLEGAL_INST         = 2,
    BREAKPOINT           = 3,
    LOAD_ADDR_MISALIGNED = 4,
    LOAD_ACCESS_FAULT    = 5,
    STORE_ADDR_MISALIGNED= 6,
    STORE_AMO_FAULT      = 7,
    ECALL_FROM_U_MODE    = 8,
    ECALL_FROM_S_MODE    = 9,
    // 10–11 reserved in S-mode cause table
    INST_PAGE_FAULT= 12,
    LOAD_PAGE_FAULT= 13,
    // 14 reserved
    STORE_PAGE_FAULT= 15,
    SOFTWARE_CHECK  = 18,
    HARDWARE_ERROR  = 19,
};

/// scause Interrupt Code when Interrupt=1 (Privileged ISA 1.13 Table).
enum class InterruptCause : uint8_t {
    SUPERVISOR_SOFTWARE= 1,
    SUPERVISOR_TIMER   = 5,
    SUPERVISOR_EXTERNAL= 9,
    COUNTER_OVERFLOW   = 13,
};

/// One-shot hook table registered before traps are enabled.
/// Plain function pointers on purpose: ISR-safe, no heap.
struct Hooks {
    void (*tick_)() noexcept {};
    void (*externalIRQ_)(uint16_t hart) noexcept {}; // hart: RISC-V hardware thread id
    void (*resched_)() noexcept {};
};

/// One trap's CSR snapshot; lives on the interrupted stack for the call only.
struct Context {
    uint64_t scause_ {};
    uint64_t sepc_ {};
    uint64_t stval_ {};
    uint64_t sstatus_ {};
    uint64_t hartId_ {};

    [[nodiscard]] bool IsInterrupt() const;
    [[nodiscard]] bool IsFromUser() const;
    uint64_t Code() const;
};

/// S-mode trap path: vector install, dispatch and hook registry.
/// Shared state lives in private static members; each trap's Context stays on the stack.
class Handler {
private:
    static constexpr uint32_t S_MAX_HARTS= 8;

    static inline Hooks g_Hooks {};
    static inline std::array<bool, S_MAX_HARTS> g_IsReschedPending {}; // per-hart; RequestResched / OnTrap own the flag
public:
    /// Install stvec (direct mode) and clear sscratch; call before enabling IRQs.
    static void Init();

    /// C-level trap entry, called from s_trap_handler.
    static void OnTrap();

    /// sscratch protocol: 0 while in S-mode, &HartScratch before sret to U-mode.
    static void ArmUserScratch(HartScratch &scratch);

    /// Replace the hook table. Call once before Init(); omitted fields stay empty.
    static void Register(const Hooks &hooks);

    /// Defer a reschedule to the next trap exit; safe to call from any handler.
    static void RequestResched();

    [[nodiscard]] static std::string_view ExceptionName(uint64_t eCode);
    [[nodiscard]] static std::string_view InterruptName(uint64_t eCode);

private:
    static Context capture();
    static void handleInterrupt(const Context &ctx);
    static uint64_t handleException(const Context &ctx);
    static void handleExternal(const Context &ctx);
    [[noreturn]] static void panic(const Context &ctx, const char *pMsg);
    static size_t hartIndex(uint64_t hartId) noexcept;
};

} // namespace trap
