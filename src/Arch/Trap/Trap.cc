/**
 * @file Trap.cc
 * @brief Supervisor-mode trap dispatch
 */

#include <bit>
#include <cstdint>
#include <string_view>

#include "CSR/CSRManager.hh"
#include "IRQ/Plic.hh"
#include "Platform/MemLayout.hh"
#include "Trap/Trap.hh"

extern "C" void s_trap_vector_base(void);

namespace arch::trap {

namespace {

void (*g_tickHandler)() noexcept= nullptr;
void (*g_irqHandlers[irq::Plic::G_MaxIRQ + 1U])() noexcept {};

void log(std::string_view msg) noexcept
{
    (void)dts::qemu::g_uart0.Puts(msg);
}

void logU64Hex(uint64_t value) noexcept
{
    constexpr char G_DIGITS[]= "0123456789abcdef";
    char buf[18]= { '0', 'x' };
    for(int i= 0; i < 16; ++i) {
        buf[2 + i]= G_DIGITS[(value >> (60 - 4 * i)) & 0xFU];
    }
    (void)dts::qemu::g_uart0.Puts(std::string_view { buf, 18 });
}

void logU64Dec(uint64_t value) noexcept
{
    char buf[20] {};
    int n= 0;
    if(0U == value) {
        buf[n++]= '0';
    } else {
        char tmp[20] {};
        int m= 0;
        while(0U != value) {
            tmp[m++]= static_cast<char>('0' + (value % 10U));
            value/= 10U;
        }
        while(m > 0) {
            buf[n++]= tmp[--m];
        }
    }
    (void)dts::qemu::g_uart0.Puts(std::string_view { buf, static_cast<size_t>(n) });
}

} // namespace

std::string_view SupervisorTrap::ExceptionName(uint64_t code) noexcept
{
    switch(static_cast<SyncException>(code)) {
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

std::string_view SupervisorTrap::InterruptName(uint64_t code) noexcept
{
    switch(static_cast<InterruptCause>(code)) {
    case InterruptCause::SUPERVISOR_SOFTWARE: return "supervisor software";
    case InterruptCause::SUPERVISOR_TIMER:    return "supervisor timer";
    case InterruptCause::SUPERVISOR_EXTERNAL: return "supervisor external";
    case InterruptCause::COUNTER_OVERFLOW:    return "counter overflow";
    default:                                  return "unknown";
    }
}

SupervisorTrap &SupervisorTrap::Current() noexcept
{
    return ForHart(csr::Manager::CPUId());
}

SupervisorTrap &SupervisorTrap::ForHart(uint64_t hartId) noexcept
{
    static SupervisorTrap s_traps[G_kMaxHarts] {};
    return s_traps[hartId < G_kMaxHarts ? hartId : 0];
}

void SupervisorTrap::SetTickHandler(void (*pHandler)() noexcept) noexcept
{
    g_tickHandler= pHandler;
}

void SupervisorTrap::SetIrqHandler(uint32_t irq, void (*pHandler)() noexcept) noexcept
{
    if(irq > irq::Plic::G_MaxIRQ) {
        return;
    }
    g_irqHandlers[irq]= pHandler;
}

void SupervisorTrap::setupVector() noexcept
{
    csr::Manager::Instance().WriteStvec(std::bit_cast<uint64_t>(&s_trap_vector_base));
}

[[noreturn]] void SupervisorTrap::panic(const char *pMsg) noexcept
{
    log("PANIC hart");
    logU64Dec(HartId_);
    log(": ");
    log(pMsg);
    log(" scause=");
    logU64Dec(Scause_.code_);
    log(" (");
    log(ExceptionName(Scause_.code_));
    log(") sepc=");
    logU64Hex(Epc_);
    log(" stval=");
    logU64Hex(Stval_);
    log("\n");
    while(true) {
        __asm__ volatile("wfi");
    }
}

void SupervisorTrap::OnTrap() noexcept
{
    auto &csr   = csr::Manager::Instance();
    Scause_.raw_= csr.ReadScause();
    Epc_        = csr.ReadSepc();
    Stval_      = csr.ReadStval();
    Sstatus_    = csr.ReadSstatus();
    HartId_     = csr::Manager::CPUId();

    if(!csr::Manager::IsFromSupervisorMode(Sstatus_)) {
        panic("trap not from supervisor mode");
    }

    const uint64_t NewEpc= (0U != Scause_.interrupt_) ? handleInterrupt(csr) : handleException();
    if(NewEpc != Epc_) {
        csr.WriteSepc(NewEpc);
    }
}

void SupervisorTrap::Init()
{
    setupVector();
}

void SupervisorTrap::handleExternal() noexcept
{
    const uint32_t Irq= irq::Plic::Claim();
    if(0U == Irq) {
        return;
    }

    if(Irq <= irq::Plic::G_MaxIRQ && nullptr != g_irqHandlers[Irq]) {
        g_irqHandlers[Irq]();
    } else {
        log("IRQ: unhandled plic irq=");
        logU64Dec(Irq);
        log("\n");
    }

    irq::Plic::Complete(Irq);
}

uint64_t SupervisorTrap::handleInterrupt(csr::Manager &csr) noexcept
{
    switch(static_cast<InterruptCause>(Scause_.code_)) {
    case InterruptCause::SUPERVISOR_SOFTWARE:
        log("IRQ: ");
        log(InterruptName(Scause_.code_));
        log(" hart=");
        logU64Dec(HartId_);
        log("\n");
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
        log("IRQ: ");
        log(InterruptName(Scause_.code_));
        log(" hart=");
        logU64Dec(HartId_);
        log("\n");
        break;

    default:
        log("IRQ: unknown cause=");
        logU64Dec(Scause_.code_);
        log(" hart=");
        logU64Dec(HartId_);
        log("\n");
        break;
    }
    return Epc_;
}

uint64_t SupervisorTrap::handleException() noexcept
{
    const auto Kind= static_cast<SyncException>(Scause_.code_);

    switch(Kind) {
    case SyncException::BREAKPOINT:
        log("EXC: ");
        log(ExceptionName(Scause_.code_));
        log(" sepc=");
        logU64Hex(Epc_);
        log("\n");
        return Epc_ + 4U;

    case SyncException::ECALL_FROM_U_MODE:
    case SyncException::ECALL_FROM_S_MODE:
        log("EXC: ");
        log(ExceptionName(Scause_.code_));
        log(" sepc=");
        logU64Hex(Epc_);
        log(" stval=");
        logU64Hex(Stval_);
        log("\n");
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
