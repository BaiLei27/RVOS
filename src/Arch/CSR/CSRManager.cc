#include "CSR/CSRManager.hh"

#include <bit>

#ifdef RVOS_BOOT_OPENSBI
/**
 * DTB physical address from OpenSBI hand-off (a1). Not a mode flag — payload
 * only, same role as Linux early DT pointer.
 */
extern "C" {
    volatile uint64_t g_bootDtb= 0;
}
#endif

namespace arch::csr {

uint64_t Manager::ReadSStatus()
{
    return readCSR<Reg::SSTATUS>();
}

uint64_t Manager::ReadSEpc()
{
    return readCSR<Reg::SEPC>();
}

uint64_t Manager::ReadSCause()
{
    return readCSR<Reg::SCAUSE>();
}

uint64_t Manager::ReadSTval()
{
    return readCSR<Reg::STVAL>();
}

uint64_t Manager::ReadTime()
{
    return readCSR<Reg::TIME>();
}

uint64_t Manager::MHartId()
{
    // Current privilege is not readable from any CSR (RISC-V intentional).
    // After early boot, hartid lives in tp (OpenSBI: a0; -bios none: mhartid→tp).
    return CPUid();
}

void Manager::WriteSStatus(uint64_t value)
{
    writeCSR<Reg::SSTATUS>(value);
}

void Manager::WriteSEpc(uint64_t value)
{
    writeCSR<Reg::SEPC>(value);
}

void Manager::WriteSTvec(uint64_t value)
{
    writeCSR<Reg::STVEC>(value);
}

void Manager::WriteSScratch(uint64_t value)
{
    writeCSR<Reg::SSCRATCH>(value);
}

void Manager::SetStimecmpIntervalTicks()
{
    writeCSR<Reg::STIMECMP>(ReadTime() + static_cast<uint64_t>(Timer::INTERVAL_TICKS));
}

bool Manager::IsFromSupervisorMode(uint64_t sstatus)
{
    return (sstatus & static_cast<uint64_t>(SStatus::SPP)) != 0;
}

bool Manager::IsFromUserMode(uint64_t sstatus)
{
    return (sstatus & static_cast<uint64_t>(SStatus::SPP)) == 0;
}

#ifndef RVOS_BOOT_OPENSBI

void Manager::delegateIRQExceptionToSupervisorMode()
{
    writeCSR<Reg::MEDELEG>(static_cast<uint64_t>(MEdeleg::ALL));
    writeCSR<Reg::MIDELEG>(static_cast<uint64_t>(MIdeleg::ALL));
    setCSRBits<Reg::SIE>(static_cast<uint64_t>(Sie::SEIE) | static_cast<uint64_t>(Sie::STIE));
}

void Manager::setupPMP()
{
    writeCSR<Reg::PMPADDR0>(static_cast<uint64_t>(PMP::ADDR0_ALL));
    writeCSR<Reg::PMPCFG0>(static_cast<uint64_t>(PMP::CFG0_NAPOT_RWX));
}

void Manager::initializeTimer()
{
    setCSRBits<Reg::MENVCFG>(static_cast<uint64_t>(MEnvcfg::STCE));
    setCSRBits<Reg::MCOUNTEREN>(static_cast<uint64_t>(MCounteren::TIME));
    SetStimecmpIntervalTicks();
}

#endif // !RVOS_BOOT_OPENSBI

void Manager::StartSupervisorMode(void (*pEntry)())
{
#ifdef RVOS_BOOT_OPENSBI
    // Compile-time S-mode payload (Zephyr EXTERNAL_SBI / Linux !RISCV_M_MODE):
    // OpenSBI already did M bring-up; never emit M CSR ops into this binary.
    writeCSR<Reg::SATP>(0);
    setCSRBits<Reg::SIE>(static_cast<uint64_t>(Sie::SEIE) | static_cast<uint64_t>(Sie::STIE));
    SetStimecmpIntervalTicks();
    pEntry();
#else
    // Compile-time M-mode entry (picolibc crt, -bios none): xv6-style M→S.
    uint64_t mstatus= readCSR<Reg::MSTATUS>();
    mstatus&= ~static_cast<uint64_t>(MStatusMpp::MASK);
    mstatus|= static_cast<uint64_t>(MStatusMpp::S);
    writeCSR<Reg::MEPC>(std::bit_cast<uint64_t>(pEntry));
    writeCSR<Reg::MSTATUS>(mstatus);

    writeCSR<Reg::SATP>(0);
    delegateIRQExceptionToSupervisorMode();
    setupPMP();
    initializeTimer();

    writeTp(readCSR<Reg::MHARTID>());
    __asm__ volatile("mret");
#endif
    __builtin_unreachable();
}

uint64_t Manager::CPUid()
{
    uint64_t hartid= 0;
    __asm__ volatile("mv %0, tp" : "=r"(hartid));
    return hartid;
}

void Manager::writeTp(uint64_t value)
{
    __asm__ volatile("mv tp, %0" : : "r"(value));
}

void Manager::EnableInterrupts()
{
    setCSRBits<Reg::SSTATUS>(static_cast<uint64_t>(SStatus::SIE));
}

void Manager::DisableInterrupts()
{
    clearCSRBits<Reg::SSTATUS>(static_cast<uint64_t>(SStatus::SIE));
}

void Manager::EnableTimerInterrupt()
{
    setCSRBits<Reg::SIE>(static_cast<uint64_t>(Sie::STIE));
}

void Manager::DisableTimerInterrupt()
{
    clearCSRBits<Reg::SIE>(static_cast<uint64_t>(Sie::STIE));
}
} // namespace arch::csr
