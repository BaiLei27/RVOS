#include "CSR/CSRManager.hh"

#include <bit>
#include <cstdint>

/**
 * Set to 1 by os_start.S when the hart is already in S-mode (OpenSBI boot).
 * Reading mstatus.MPP to detect this is not possible from S-mode because that
 * CSR access itself traps, so a boot-time flag is the only safe signal.
 * extern "C" keeps the symbol name unmangled for the assembly reference.
 */
extern "C" {
volatile uint64_t g_bootInSupervisorMode= 0;
}

namespace arch::csr {

uint64_t Manager::ReadSStatus() noexcept
{
    return readCSR<Reg::SSTATUS>();
}

uint64_t Manager::ReadSEpc() noexcept
{
    return readCSR<Reg::SEPC>();
}

uint64_t Manager::ReadSCause() noexcept
{
    return readCSR<Reg::SCAUSE>();
}

uint64_t Manager::ReadSTval() noexcept
{
    return readCSR<Reg::STVAL>();
}

uint64_t Manager::ReadTime() noexcept
{
    return readCSR<Reg::TIME>();
}

uint64_t Manager::ReadMHartid() noexcept
{
    return readCSR<Reg::MHARTID>();
}

void Manager::WriteSStatus(uint64_t value) noexcept
{
    writeCSR<Reg::SSTATUS>(value);
}

void Manager::WriteSEpc(uint64_t value) noexcept
{
    writeCSR<Reg::SEPC>(value);
}

void Manager::WriteSTvec(uint64_t value) noexcept
{
    writeCSR<Reg::STVEC>(value);
}

void Manager::WriteSScratch(uint64_t value) noexcept
{
    writeCSR<Reg::SSCRATCH>(value);
}

void Manager::SetStimecmpIntervalTicks() noexcept
{
    writeCSR<Reg::STIMECMP>(ReadTime() + static_cast<uint64_t>(Timer::INTERVAL_TICKS));
}

bool Manager::IsFromSupervisorMode(uint64_t sstatus) noexcept
{
    return (sstatus & static_cast<uint64_t>(SStatus::SPP)) != 0;
}

bool Manager::IsFromUserMode(uint64_t sstatus) noexcept
{
    return (sstatus & static_cast<uint64_t>(SStatus::SPP)) == 0;
}

void Manager::delegateIRQExceptionToSupervisorMode() noexcept
{
    writeCSR<Reg::MEDELEG>(static_cast<uint64_t>(MEdeleg::ALL));
    writeCSR<Reg::MIDELEG>(static_cast<uint64_t>(MIdeleg::ALL));
    setCSRBits<Reg::SIE>(static_cast<uint64_t>(Sie::SEIE) | static_cast<uint64_t>(Sie::STIE));
}

void Manager::setupPmp() noexcept
{
    writeCSR<Reg::PMPADDR0>(static_cast<uint64_t>(PMP::ADDR0_ALL));
    writeCSR<Reg::PMPCFG0>(static_cast<uint64_t>(PMP::CFG0_NAPOT_RWX));
}

void Manager::initializeTimer() noexcept
{
    setCSRBits<Reg::MENVCFG>(static_cast<uint64_t>(MEnvcfg::STCE));
    setCSRBits<Reg::MCOUNTEREN>(static_cast<uint64_t>(MCounteren::TIME));
    SetStimecmpIntervalTicks();
}

void Manager::StartSupervisorMode(void (*pEntry)()) noexcept
{
    // OpenSBI already placed us in S-mode: every M-mode CSR below (mstatus,
    // mepc, medeleg, mideleg, pmpcfg, menvcfg, mcounteren) would fault, and
    // mret is illegal. Jump straight to the supervisor entry instead.
    if(0U != g_bootInSupervisorMode) {
        pEntry();
        __builtin_unreachable();
    }

    // set M Previous Privilege mode to Supervisor, for mret.
    uint64_t mstatus= readCSR<Reg::MSTATUS>();
    mstatus&= ~static_cast<uint64_t>(MStatusMpp::MASK);
    mstatus|= static_cast<uint64_t>(MStatusMpp::S);
    // set M Exception Program Counter to entry, for mret.
    writeCSR<Reg::MEPC>(std::bit_cast<uint64_t>(pEntry));

    writeCSR<Reg::MSTATUS>(mstatus);

    // disable paging for now.
    writeCSR<Reg::SATP>(0);
    // delegate all interrupts and exceptions to supervisor mode.
    delegateIRQExceptionToSupervisorMode();
    // configure Physical Memory Protection to give supervisor mode
    // access to all of physical memory.
    setupPmp();
    // ask for clock interrupts.
    initializeTimer();

    // keep each CPU's hartid in its tp register, for cpuid().
    writeTp(ReadMHartid());
    // switch to supervisor mode and jump to pEntry().
    __asm__ volatile("mret");
    __builtin_unreachable();
}

uint64_t Manager::CPUid() noexcept
{
    uint64_t hartid= 0;
    __asm__ volatile("mv %0, tp" : "=r"(hartid));
    return hartid;
}

void Manager::writeTp(uint64_t value) noexcept
{
    __asm__ volatile("mv tp, %0" : : "r"(value));
}

void Manager::EnableInterrupts() noexcept
{
    setCSRBits<Reg::SSTATUS>(static_cast<uint64_t>(SStatus::SIE));
}

void Manager::DisableInterrupts() noexcept
{
    clearCSRBits<Reg::SSTATUS>(static_cast<uint64_t>(SStatus::SIE));
}

void Manager::EnableTimerInterrupt() noexcept
{
    setCSRBits<Reg::SIE>(static_cast<uint64_t>(Sie::STIE));
}

void Manager::DisableTimerInterrupt() noexcept
{
    clearCSRBits<Reg::SIE>(static_cast<uint64_t>(Sie::STIE));
}
} // namespace arch::csr
