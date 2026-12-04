#include "CSR/CSRManager.hh"

#include <bit>
#include <cstdint>

namespace arch::csr {

uint64_t Manager::ReadSstatus() noexcept
{
    return readCSR<Reg::SSTATUS>();
}

uint64_t Manager::ReadSepc() noexcept
{
    return readCSR<Reg::SEPC>();
}

uint64_t Manager::ReadScause() noexcept
{
    return readCSR<Reg::SCAUSE>();
}

uint64_t Manager::ReadStval() noexcept
{
    return readCSR<Reg::STVAL>();
}

uint64_t Manager::ReadTime() noexcept
{
    return readCSR<Reg::TIME>();
}

uint64_t Manager::ReadMhartid() noexcept
{
    return readCSR<Reg::MHARTID>();
}

void Manager::WriteSstatus(uint64_t value) noexcept
{
    writeCSR<Reg::SSTATUS>(value);
}

void Manager::WriteSepc(uint64_t value) noexcept
{
    writeCSR<Reg::SEPC>(value);
}

void Manager::WriteStvec(uint64_t value) noexcept
{
    writeCSR<Reg::STVEC>(value);
}

void Manager::SetStimecmpIntervalTicks() noexcept
{
    writeCSR<Reg::STIMECMP>(ReadTime() + static_cast<uint64_t>(Timer::INTERVAL_TICKS));
}

bool Manager::IsFromSupervisorMode(uint64_t sstatus) noexcept
{
    return (sstatus & static_cast<uint64_t>(SstatusFlag::SPP)) != 0;
}

void Manager::delegateIrqExceptionToSupervisorMode() noexcept
{
    writeCSR<Reg::MEDELEG>(static_cast<uint64_t>(MedelegFlag::ALL));
    writeCSR<Reg::MIDELEG>(static_cast<uint64_t>(MidelegFlag::ALL));
    setCSRBits<Reg::SIE>(static_cast<uint64_t>(SieFlag::SEIE) | static_cast<uint64_t>(SieFlag::STIE));
}

void Manager::setupPmp() noexcept
{
    writeCSR<Reg::PMPADDR0>(static_cast<uint64_t>(PmpFlag::ADDR0_ALL));
    writeCSR<Reg::PMPCFG0>(static_cast<uint64_t>(PmpFlag::CFG0_NAPOT_RWX));
}

void Manager::initializeTimer() noexcept
{
    setCSRBits<Reg::MENVCFG>(static_cast<uint64_t>(MenvcfgFlag::STCE));
    setCSRBits<Reg::MCOUNTEREN>(static_cast<uint64_t>(McounterenFlag::TIME));
    SetStimecmpIntervalTicks();
}

void Manager::StartSupervisorMode(void (*pEntry)()) noexcept
{
    // set M Previous Privilege mode to Supervisor, for mret.
    uint64_t mstatus= readCSR<Reg::MSTATUS>();
    mstatus&= ~static_cast<uint64_t>(MstatusMppFlag::MASK);
    mstatus|= static_cast<uint64_t>(MstatusMppFlag::S);
    // set M Exception Program Counter to entry, for mret.
    writeCSR<Reg::MEPC>(std::bit_cast<uint64_t>(pEntry));

    writeCSR<Reg::MSTATUS>(mstatus);

    // disable paging for now.
    writeCSR<Reg::SATP>(0);
    // delegate all interrupts and exceptions to supervisor mode.
    delegateIrqExceptionToSupervisorMode();
    // configure Physical Memory Protection to give supervisor mode
    // access to all of physical memory.
    setupPmp();
    // ask for clock interrupts.
    initializeTimer();

    // keep each CPU's hartid in its tp register, for cpuid().
    writeTp(ReadMhartid());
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
    setCSRBits<Reg::SSTATUS>(static_cast<uint64_t>(SstatusFlag::SIE));
}

void Manager::DisableInterrupts() noexcept
{
    clearCSRBits<Reg::SSTATUS>(static_cast<uint64_t>(SstatusFlag::SIE));
}

void Manager::EnableTimerInterrupt() noexcept
{
    setCSRBits<Reg::SIE>(static_cast<uint64_t>(SieFlag::STIE));
}

void Manager::DisableTimerInterrupt() noexcept
{
    clearCSRBits<Reg::SIE>(static_cast<uint64_t>(SieFlag::STIE));
}
} // namespace arch::csr
