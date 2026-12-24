#include "CSR/CSRManager.hh"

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
    return Read<SReg::SSTATUS>();
}

uint64_t Manager::ReadSEpc()
{
    return Read<SReg::SEPC>();
}

uint64_t Manager::ReadSCause()
{
    return Read<SReg::SCAUSE>();
}

uint64_t Manager::ReadSTval()
{
    return Read<SReg::STVAL>();
}

uint64_t Manager::ReadTime()
{
    return Read<UReg::TIME>();
}

uint64_t Manager::MHartId()
{
    // Current privilege is not readable from any CSR (RISC-V intentional).
    // After early boot, hartid lives in tp (OpenSBI: a0; -bios none: mhartid→tp).
    return CPUid();
}

void Manager::WriteSStatus(uint64_t value)
{
    Write<SReg::SSTATUS>(value);
}

void Manager::WriteSEpc(uint64_t value)
{
    Write<SReg::SEPC>(value);
}

void Manager::WriteSTvec(uint64_t value)
{
    Write<SReg::STVEC>(value);
}

void Manager::WriteSScratch(uint64_t value)
{
    Write<SReg::SSCRATCH>(value);
}

void Manager::SetStimecmpIntervalTicks()
{
    Write<SReg::STIMECMP>(Read<UReg::TIME>() + static_cast<uint64_t>(Timer::INTERVAL_TICKS));
}

bool Manager::IsFromSupervisorMode(uint64_t sstatus)
{
    return (sstatus & static_cast<uint64_t>(SStatus::SPP)) != 0;
}

bool Manager::IsFromUserMode(uint64_t sstatus)
{
    return (sstatus & static_cast<uint64_t>(SStatus::SPP)) == 0;
}

#ifdef RVOS_BOOT_OPENSBI

void Manager::StartSupervisorMode(void (*pEntry)())
{
    // S-mode payload: SReg/UReg only — MReg fails xCSR under OpenSBI.
    Write<SReg::SATP>(0);
    SetBits<SReg::SIE>(static_cast<uint64_t>(SIe::SEIE) | static_cast<uint64_t>(SIe::STIE));
    SetStimecmpIntervalTicks();
    pEntry();
    __builtin_unreachable();
}

#else

void Manager::delegateIRQExceptionToSupervisorMode()
{
    Write<MReg::MEDELEG>(static_cast<uint64_t>(MEdeleg::ALL));
    Write<MReg::MIDELEG>(static_cast<uint64_t>(MIdeleg::ALL));
    SetBits<SReg::SIE>(static_cast<uint64_t>(SIe::SEIE) | static_cast<uint64_t>(SIe::STIE));
}

void Manager::setupPMP()
{
    Write<MReg::PMPADDR0>(static_cast<uint64_t>(PMP::ADDR0_ALL));
    Write<MReg::PMPCFG0>(static_cast<uint64_t>(PMP::CFG0_TOR_RWX));
}

void Manager::initializeTimer()
{
    SetBits<MReg::MENVCFG>(static_cast<uint64_t>(MEnvcfg::STCE));
    SetBits<MReg::MCOUNTEREN>(static_cast<uint64_t>(MCounteren::TIME));
    SetStimecmpIntervalTicks();
}

void Manager::StartSupervisorMode(void (*pEntry)())
{
    // M→S bring-up: MReg allowed only in this build; then SReg after mret.
    uint64_t mstatus= Read<MReg::MSTATUS>();
    mstatus&= ~static_cast<uint64_t>(MStatusMPP::MASK);
    mstatus|= static_cast<uint64_t>(MStatusMPP::S);
    Write<MReg::MEPC>(reinterpret_cast<uint64_t>(pEntry));
    Write<MReg::MSTATUS>(mstatus);

    Write<SReg::SATP>(0);
    delegateIRQExceptionToSupervisorMode();
    setupPMP();
    initializeTimer();

    writeTp(Read<MReg::MHARTID>());
    __asm__ volatile("mret");

    __builtin_unreachable();
}

#endif // RVOS_BOOT_OPENSBI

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
    SetBits<SReg::SSTATUS>(static_cast<uint64_t>(SStatus::SIE));
}

void Manager::DisableInterrupts()
{
    ClearBits<SReg::SSTATUS>(static_cast<uint64_t>(SStatus::SIE));
}

uint64_t Manager::SaveAndDisableInterrupts()
{
    uint64_t sstatus= 0;
    __asm__ volatile("csrrci %0, sstatus, %1" : "=r"(sstatus) : "i"(static_cast<uint16_t>(SStatus::SIE)) : "memory");
    return sstatus;
}

void Manager::RestoreInterrupts(uint64_t savedSstatus)
{
    if(0U != (savedSstatus & static_cast<uint64_t>(SStatus::SIE))) { // restore only SIE; other sstatus bits stay
        SetBits<SReg::SSTATUS>(static_cast<uint64_t>(SStatus::SIE));
    }
}

void Manager::EnableTimerInterrupt()
{
    SetBits<SReg::SIE>(static_cast<uint64_t>(SIe::STIE));
}

void Manager::DisableTimerInterrupt()
{
    ClearBits<SReg::SIE>(static_cast<uint64_t>(SIe::STIE));
}

} // namespace arch::csr
