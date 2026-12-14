/**
 * @file Trap.cc
 * @brief Supervisor-mode trap dispatch
 */

#include <bit>
#include <cstdint>
#include <string_view>

#include "CSR/CSRManager.hh"
#include "Device/DevManager.hh"
#include "Drivers/Intc/Plic.hh"
#include "Platform/Board.hh"
#include "Trap/Trap.hh"

extern "C" void s_trap_vector_base(void);

namespace arch::trap {

using dev::DEC;
using dev::HEX;

namespace {

    constexpr uint32_t G_MAX_IRQ= 31U;

    void (*g_tickHandler)() noexcept= nullptr;
    void (*g_irqHandlers[G_MAX_IRQ + 1U])() noexcept {};

    /// Console registered with dev::Manager; never bound to a concrete UART.
    const dev::Console &Console()
    {
        return dev::Manager::Instance().Console();
    }

} // namespace

std::string_view SupervisorTrap::ExceptionName(uint64_t eCode)
{
    switch(static_cast<SyncException>(eCode)) {
    case SyncException::INST_ADDR_MISALIGNED:  return "inst addr misaligned";
    case SyncException::INST_ACCESS_FAULT:     return "inst access fault";
    case SyncException::ILLEGAL_INST:          return "illegal instruction";
    case SyncException::BREAKPOINT:            return "breakpoint";
    case SyncException::LOAD_ADDR_MISALIGNED:  return "load addr misaligned";
    case SyncException::LOAD_ACCESS_FAULT:     return "load access fault";
    case SyncException::STORE_ADDR_MISALIGNED: return "store addr misaligned";
    case SyncException::STORE_AMO_FAULT:       return "store/amo access fault";
    case SyncException::ECALL_FROM_U_MODE:     return "ecall from U-mode";
    case SyncException::ECALL_FROM_S_MODE:     return "ecall from S-mode";
    case SyncException::INST_PAGE_FAULT:       return "inst page fault";
    case SyncException::LOAD_PAGE_FAULT:       return "load page fault";
    case SyncException::STORE_PAGE_FAULT:      return "store/amo page fault";
    case SyncException::SOFTWARE_CHECK:        return "software check";
    case SyncException::HARDWARE_ERROR:        return "hardware error";
    default:                                   return "unknown";
    }
}

std::string_view SupervisorTrap::InterruptName(uint64_t eCode)
{
    switch(static_cast<InterruptCause>(eCode)) {
    case InterruptCause::SUPERVISOR_SOFTWARE: return "supervisor software";
    case InterruptCause::SUPERVISOR_TIMER:    return "supervisor timer";
    case InterruptCause::SUPERVISOR_EXTERNAL: return "supervisor external";
    case InterruptCause::COUNTER_OVERFLOW:    return "counter overflow";
    default:                                  return "unknown";
    }
}

SupervisorTrap &SupervisorTrap::Current()
{
    return ForHart(csr::Manager::CPUid());
}

SupervisorTrap &SupervisorTrap::ForHart(uint64_t hartId)
{
    static SupervisorTrap s_traps[G_MAX_HARTS] {};
    return s_traps[hartId < G_MAX_HARTS ? hartId : 0];
}

void SupervisorTrap::SetTickHandler(void (*pHandler)() noexcept)
{
    g_tickHandler= pHandler;
}

void SupervisorTrap::SetIRQHandler(uint16_t irq, void (*pHandler)() noexcept)
{
    if(irq > G_MAX_IRQ) {
        return;
    }
    g_irqHandlers[irq]= pHandler;
}

void SupervisorTrap::setupVector()
{
    auto &csr= csr::Manager::Instance();
    csr.WriteSTvec(std::bit_cast<uint64_t>(&s_trap_vector_base));
    csr.WriteSScratch(0); // S-mode: sscratch==0 (U-mode will ArmUserScratch)
}

void SupervisorTrap::ClearScratch()
{
    csr::Manager::Instance().WriteSScratch(0);
}

void SupervisorTrap::ArmUserScratch(HartScratch &scratch)
{
    csr::Manager::Instance().WriteSScratch(std::bit_cast<uint64_t>(&scratch));
}

[[noreturn]] void SupervisorTrap::panic(const char *pMsg)
{
    Console().Print("RVOS: PANIC hart[",
                    DEC(HartId_),
                    "]: ",
                    pMsg,
                    " scause=",
                    DEC(SCause_.code_),
                    " (",
                    ExceptionName(SCause_.code_),
                    ")",
                    " sepc=",
                    HEX(Epc_),
                    " stval=",
                    HEX(STval_),
                    '\n');

    for(;;) {
        __asm__ volatile("wfi");
    }
}

void SupervisorTrap::OnTrap()
{
    auto &csr   = csr::Manager::Instance();
    SCause_.raw_= csr.ReadSCause();
    Epc_        = csr.ReadSEpc();
    STval_      = csr.ReadSTval();
    SStatus_    = csr.ReadSStatus();
    HartId_     = csr::Manager::CPUid();

    // Kernel traps arrive with SPP=S. U→S is routed via s_trap_from_user until
    // a process TrapFrame path is wired; keep this guard for stray entries.
    if(csr::Manager::IsFromUserMode(SStatus_)) {
        panic("U-mode trap reached OnTrap without user frame path");
    }

    const uint64_t NEW_EPC= (0U != SCause_.interrupt_) ? handleInterrupt(csr) : handleException();
    if(NEW_EPC != Epc_) {
        csr.WriteSEpc(NEW_EPC);
    }
}

void SupervisorTrap::Init()
{
    setupVector();
}

void SupervisorTrap::handleExternal()
{
    auto &intc= dts::board::ActiveIntc();

    const uint32_t IRQ= intc.Claim(HartId_);
    if(0U == IRQ) {
        return;
    }

    if(IRQ <= G_MAX_IRQ && nullptr != g_irqHandlers[IRQ]) {
        g_irqHandlers[IRQ]();
    } else {
        Console().Print("IRQ: unhandled ", intc.Name(), " irq=", DEC(IRQ), '\n');
    }

    intc.Complete(HartId_, IRQ);
}

uint64_t SupervisorTrap::handleInterrupt(csr::Manager &csr)
{
    switch(static_cast<InterruptCause>(SCause_.code_)) {
    case InterruptCause::SUPERVISOR_SOFTWARE:
        Console().Print("IRQ: ", InterruptName(SCause_.code_), " hart=", DEC(HartId_), '\n');
        break;

    case InterruptCause::SUPERVISOR_TIMER: {
        csr.SetStimecmpIntervalTicks();
        if(nullptr != g_tickHandler) {
            g_tickHandler();
        }
        break;
    }

    case InterruptCause::SUPERVISOR_EXTERNAL:
        handleExternal();
        break;

    case InterruptCause::COUNTER_OVERFLOW:
        Console().Print("IRQ: ", InterruptName(SCause_.code_), " hart=", DEC(HartId_), '\n');
        break;

    default:
        Console().Print("IRQ: unknown cause=", DEC(SCause_.code_), " hart=", DEC(HartId_), '\n');
        break;
    }
    return Epc_;
}

uint64_t SupervisorTrap::handleException()
{
    auto kind= static_cast<SyncException>(SCause_.code_);

    switch(kind) {
    case SyncException::BREAKPOINT:
        Console().Print("EXC: ", ExceptionName(SCause_.code_), " sepc=", HEX(Epc_), '\n');
        return Epc_ + 4U;

    case SyncException::ECALL_FROM_U_MODE:
    case SyncException::ECALL_FROM_S_MODE:
        Console().Print("EXC: ", ExceptionName(SCause_.code_), " sepc=", HEX(Epc_), " stval=", HEX(STval_), '\n');
        return Epc_ + 4U;

    case SyncException::ILLEGAL_INST:
    case SyncException::INST_ADDR_MISALIGNED:
    case SyncException::INST_ACCESS_FAULT:
    case SyncException::LOAD_ADDR_MISALIGNED:
    case SyncException::LOAD_ACCESS_FAULT:
    case SyncException::STORE_ADDR_MISALIGNED:
    case SyncException::STORE_AMO_FAULT:
    case SyncException::INST_PAGE_FAULT:
    case SyncException::LOAD_PAGE_FAULT:
    case SyncException::STORE_PAGE_FAULT:
    case SyncException::SOFTWARE_CHECK:
    case SyncException::HARDWARE_ERROR:
        panic("fatal sync exception");

    default:
        panic("unknown sync exception");
    }
}

} // namespace arch::trap

extern "C" void s_trap_handler()
{
    arch::trap::SupervisorTrap::Current().OnTrap();
}

extern "C" void s_trap_from_user(arch::trap::HartScratch *pScratch)
{
    // Placeholder until U-mode processes exist: switch already done in asm.
    (void)pScratch;
    dev::Manager::Instance().Console().Print("RVOS: PANIC: U-mode trap not implemented\n");

    for(;;) {
        __asm__ volatile("wfi");
    }
}
