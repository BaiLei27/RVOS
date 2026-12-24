/**
 * @file CSRManager.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Machine / supervisor CSR access (xv6 start.c style bring-up).
 *
 * Use SReg::* / UReg::* for kernel CSR access; MReg::* only in -bios none
 * bring-up. Under RVOS_BOOT_OPENSBI, xCSR is sCSR|uCSR, so MReg fails to compile.
 *
 * @version 0.1
 * @ref
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <concepts>
#include <cstdint>

#include "Util/ISingleton.hpp"

namespace arch::csr {

/// Unprivileged CSRs (U/S/M; counters need scounteren / mcounteren).
enum class UReg : uint16_t {
    /* Counters / timers */
    CYCLE   = 0xc00,
    TIME    = 0xc01,
    INSTRET = 0xc02,
    CYCLEH  = 0xc80, // RV32 only
    TIMEH   = 0xc81, // RV32 only
    INSTRETH= 0xc82, // RV32 only
};

/// S-mode CSRs (OpenSBI payload and post-mret kernel).
enum class SReg : uint16_t {
    /* Supervisor trap setup */
    SSTATUS   = 0x100,
    SEDELEG   = 0x102,
    SIDELEG   = 0x103,
    SIE       = 0x104,
    STVEC     = 0x105,
    SCOUNTEREN= 0x106,
    /* Supervisor trap handling */
    SSCRATCH= 0x140,
    SEPC    = 0x141,
    SCAUSE  = 0x142,
    STVAL   = 0x143,
    SIP     = 0x144,
    SATP    = 0x180,
    /* Supervisor timer (Sstc) */
    STIMECMP= 0x14d,
};

/// M-mode-only CSRs (picolibc / -bios none bring-up).
enum class MReg : uint16_t {
    /* Machine trap setup */
    MSTATUS   = 0x300,
    MISA      = 0x301,
    MEDELEG   = 0x302,
    MIDELEG   = 0x303,
    MIE       = 0x304,
    MTVEC     = 0x305,
    MCOUNTEREN= 0x306,
    MSTATUSH  = 0x310,
    MENVCFG   = 0x30A,
    /* Machine trap handling */
    MSCRATCH= 0x340,
    MEPC    = 0x341,
    MCAUSE  = 0x342,
    MTVAL   = 0x343,
    MIP     = 0x344,
    MTINST  = 0x34A,
    MTVAL2  = 0x34B,
    /* Machine information */
    MVENDORID= 0xf11,
    MARCHID  = 0xf12,
    MIMPID   = 0xf13,
    MHARTID  = 0xf14,
    /* PMP */
    PMPCFG0 = 0x3a0,
    PMPADDR0= 0x3b0,
};

template <typename R>
concept uCSR= std::same_as<R, UReg>;
template <typename R>
concept sCSR= std::same_as<R, SReg>;
template <typename R>
concept mCSR= std::same_as<R, MReg>;

// OpenSBI payload: SReg + UReg. -bios none: + MReg.
template <typename R>
concept xCSR= sCSR<R> || uCSR<R>
#ifndef RVOS_BOOT_OPENSBI
           || mCSR<R>
#endif
    ;

/// mstatus MPP field — previous privilege mode for mret (xv6 riscv.h)
enum class MStatusMPP : uint16_t {
    MASK= 3 << 11, // MPP field mask (bits 12:11)
    M   = 3 << 11, // Previous mode was Machine mode
    S   = 1 << 11, // Previous mode was Supervisor mode
    U   = 0 << 11, // Previous mode was User mode
};

/// sstatus register flags — supervisor status register
enum class SStatus : uint16_t {
    SPP = 1 << 8, // Supervisor Previous Privilege mode
    SPIE= 1 << 5, // Supervisor Previous Interrupt Enable
    UPIE= 1 << 4, // User Previous Interrupt Enable
    SIE = 1 << 1, // Supervisor Interrupt Enable
    UIE = 1 << 0, // User Interrupt Enable
};

/// sie register flags — supervisor interrupt enable register
enum class SIe : uint16_t {
    SEIE= 1 << 9, // Supervisor External Interrupt Enable
    STIE= 1 << 5, // Supervisor Timer Interrupt Enable
};

/// satp register flags — supervisor address translation and protection
enum class SAtp : uint64_t {
    SV39= 8ULL << 60, // Sv39: 39-bit virtual addressing (3-level page table)
};

/// Machine-mode Exception Delegation Register flags (medeleg) Controls which exceptions are delegated from M-mode to S-mode
enum class MEdeleg : uint16_t {
    ALL= 0xffffU, // Delegate all exceptions to S-mode

    // Instruction-related exceptions
    DIAME= 1U << 0, // Delegate Instruction Address Misaligned Exception
    DIAFE= 1U << 1, // Delegate Instruction Access Fault Exception
    DIIE = 1U << 2, // Delegate Illegal Instruction Exception
    DBE  = 1U << 3, // Delegate Breakpoint Exception

    // Load/Store-related exceptions
    DLAME= 1U << 4, // Delegate Load Address Misaligned Exception
    DLAFE= 1U << 5, // Delegate Load Access Fault Exception
    DSAME= 1U << 6, // Delegate Store/AMO Address Misaligned Exception
    DSAFE= 1U << 7, // Delegate Store/AMO Access Fault Exception

    // Environment call exceptions
    DECFU= 1U << 8, // Delegate eCall from U-mode Exception
    DECFS= 1U << 9, // Delegate eCall from S-mode Exception

    // Page fault exceptions
    DIPF = 1U << 12, // Delegate Instruction Page Fault Exception
    DLPF = 1U << 13, // Delegate Load Page Fault Exception
    DSPFE= 1U << 15, // Delegate Store/AMO Page Fault Exception
};

/// Machine-mode Interrupt Delegation Register flags (mideleg) Controls which interrupts are delegated from M-mode to S-mode
enum class MIdeleg : uint16_t {
    ALL= 0xffffU, // Delegate all interrupts to S-mode

    SSIP= 1U << 1, // Delegate Supervisor Software Interrupt Pending
    STIP= 1U << 5, // Delegate Supervisor Timer Interrupt Pending
    SEIP= 1U << 9, // Delegate Supervisor External Interrupt Pending
};

/// Machine Environment Configuration Register flags (menvcfg)
enum class MEnvcfg : uint64_t {
    STCE= 1ULL << 63, // Supervisor Timer Compare Enable — enables stimecmp for S-mode
};

/// Machine Counter-Enable Register flags (mcounteren) Controls which performance counters are accessible from lower privilege modes
enum class MCounteren : uint8_t {
    TIME= 2, // Enable time counter access from S-mode/U-mode
};

/// Timer configuration constants
enum class Timer : uint32_t {
    INTERVAL_TICKS= 1'000'000U, // Timer interrupt interval in ticks (1 second at 1MHz)
};

/// Physical Memory Protection flags (pmpcfg0 byte0 + pmpaddr0)
enum class PMP : uint64_t {
    ADDR0_ALL   = 0x3fffffffffffffULL, // pmpaddr0: top of TOR range (covers all PA with TOR)
    CFG0_TOR_RWX= 0xfULL,              // pmpcfg0: A=TOR (bits[4:3]=01), R/W/X — not NAPOT (0x1f)
};

class Manager: public ISingleton<Manager> {

public:
    using ISingleton<Manager>::ISingleton;

public:
    // Mode-safe CSR access via xCSR (S/U always; M only when !RVOS_BOOT_OPENSBI).
    template <xCSR auto C>
    [[nodiscard]] uint64_t Read();

    template <xCSR auto C>
    void Write(uint64_t value);

    template <xCSR auto C>
    void SetBits(uint64_t mask);

    template <xCSR auto C>
    void ClearBits(uint64_t mask);

    [[nodiscard]] uint64_t ReadSStatus();
    [[nodiscard]] uint64_t ReadSEpc();
    [[nodiscard]] uint64_t ReadSCause();
    [[nodiscard]] uint64_t ReadSTval();
    [[nodiscard]] uint64_t ReadTime();
    /// Hart id from tp (set at boot). Do not csrr mhartid from S-mode.
    [[nodiscard]] static uint64_t MHartId();

    void WriteSStatus(uint64_t value);
    void WriteSEpc(uint64_t value);
    void WriteSTvec(uint64_t value);
    void WriteSScratch(uint64_t value);
    void SetStimecmpIntervalTicks();

    [[nodiscard]] static bool IsFromSupervisorMode(uint64_t sstatus);
    [[nodiscard]] static bool IsFromUserMode(uint64_t sstatus);

    /**
     * Privilege path is compile-time (RVOS_BOOT_OPENSBI), like Linux
     * CONFIG_RISCV_M_MODE / Zephyr CONFIG_RISCV_S_MODE_EXTERNAL_SBI.
     * -bios none: M→S via mret. -bios default: already S-mode, call entry.
     */
    [[noreturn]] void StartSupervisorMode(void (*pEntry)());
    [[nodiscard]] static uint64_t CPUid();

    /// enable / disable S-mode interrupts (sstatus.SIE)
    void EnableInterrupts();
    void DisableInterrupts();

    /// Clear sstatus.SIE and return the previous state for RestoreInterrupts. Pairs into a nestable critical section (Zephyr irq_lock / xv6 push_off).
    [[nodiscard]] static uint64_t SaveAndDisableInterrupts();
    void RestoreInterrupts(uint64_t savedSstatus);

    /// enable / disable the S-mode timer interrupt (sie.STIE)
    void EnableTimerInterrupt();
    void DisableTimerInterrupt();

private:
    static void writeTp(uint64_t value);
#ifndef RVOS_BOOT_OPENSBI
    void initializeTimer();
    void setupPMP();
    void delegateIRQExceptionToSupervisorMode();
#endif
};

template <xCSR auto C>
uint64_t Manager::Read()
{
    uint64_t value= 0;
    __asm__ volatile("csrr %0, %1" : "=r"(value) : "i"(static_cast<uint16_t>(C)) : "memory");
    return value;
}

template <xCSR auto C>
void Manager::Write(uint64_t value)
{
    __asm__ volatile("csrw %0, %1" : : "i"(static_cast<uint16_t>(C)), "r"(value) : "memory");
}

template <xCSR auto C>
void Manager::SetBits(uint64_t mask)
{
    __asm__ volatile("csrrs zero, %0, %1" : : "i"(static_cast<uint16_t>(C)), "r"(mask) : "memory");
}

template <xCSR auto C>
void Manager::ClearBits(uint64_t mask)
{
    __asm__ volatile("csrrc zero, %0, %1" : : "i"(static_cast<uint16_t>(C)), "r"(mask) : "memory");
}

} // namespace arch::csr
