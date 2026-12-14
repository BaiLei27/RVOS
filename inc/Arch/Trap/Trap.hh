/**
 * @file Trap.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Supervisor-mode trap handling (S-mode, direct stvec).
 *
 * @version 0.1
 * @ref
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "Trap/TrapFrame.hh"

namespace arch::csr {
class Manager;
} // namespace arch::csr

namespace arch::trap {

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

/// scause Exception Code when Interrupt=1 (Privileged ISA 1.13 Table).
enum class InterruptCause : uint8_t {
    SUPERVISOR_SOFTWARE= 1,
    SUPERVISOR_TIMER   = 5,
    SUPERVISOR_EXTERNAL= 9,
    COUNTER_OVERFLOW   = 13,
};

class SupervisorTrap {
private:
    /** scause: bit63 = interrupt, bits[62:0] = code */
    union SCause {
        uint64_t raw_= 0;

        struct {
            uint64_t code_     : 63;
            uint64_t interrupt_: 1;
        };
    } SCause_;

    static constexpr size_t G_MAX_HARTS= 8;

    uint64_t HartId_ = 0;
    uint64_t Epc_    = 0;
    uint64_t SStatus_= 0;
    uint64_t STval_  = 0;

public:
    /** Per-hart trap context (not a process-wide singleton). */
    static SupervisorTrap &Current();
    static SupervisorTrap &ForHart(uint64_t hartId);

    void OnTrap();
    static void Init();

    /** sscratch=0 while in S-mode; point at HartScratch before sret to U. */
    static void ClearScratch();
    static void ArmUserScratch(struct HartScratch &scratch);

    static void SetTickHandler(void (*pHandler)() noexcept);
    static void SetIRQHandler(uint16_t irq, void (*pHandler)() noexcept);

    [[nodiscard]] static std::string_view ExceptionName(uint64_t eCode);
    [[nodiscard]] static std::string_view InterruptName(uint64_t eCode);

private:
    static void setupVector();
    uint64_t handleInterrupt(csr::Manager &csr);
    uint64_t handleException();
    void handleExternal();
    [[noreturn]] void panic(const char *pMsg);
};

} // namespace arch::trap
