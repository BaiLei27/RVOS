#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "CSR/CSRManager.hh"
#include "Device/Console.hpp"
#include "Drivers/Intc/Plic.hh"
#include "Platform/Board.hh"
#include "Trap/Trap.hh"

extern "C" void s_trap_vector_base(void);

namespace arch::trap {

namespace {

    constexpr uint32_t G_MAX_IRQ  = 31;
    constexpr uint32_t G_MAX_HARTS= 8;

    /// Per-hart trap state; folded into one struct so new per-hart fields stay together.
    struct HartTrapState {
        bool reschedPending_ {}; // set by RequestResched, consumed at trap exit
    };

    tickHandler_u g_tickHandler {};
    reschedHook_u g_reschedHook {};
    std::array<irqHandler_u, G_MAX_IRQ + 1> g_irqHandlers {};
    std::array<HartTrapState, G_MAX_HARTS> g_hartState {};

    /// System console; board BindConsole() must run before traps print.
    const dev::Console &console()
    {
        return dev::Console::Instance();
    }

    /// Hart index for per-hart state; out-of-range harts fold to slot 0.
    size_t hartIndex(uint64_t hartId) noexcept
    {
        return hartId < G_MAX_HARTS ? hartId : 0;
    }

} // namespace

bool Context::IsInterrupt() const
{
    return 0 != (scause_ >> 63);
}

bool Context::FromUser() const
{
    return 0 == (sstatus_ & static_cast<uint64_t>(::csr::SStatus::SPP));
}

uint64_t Context::Code() const
{
    return scause_ & 0x7FFF'FFFF'FFFF'FFFFULL;
}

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

Context SupervisorTrap::capture()
{
    auto &csrMgr= ::csr::Manager::Instance();
    return Context {
        .scause_ = csrMgr.ReadSCause(),
        .sepc_   = csrMgr.ReadSEpc(),
        .stval_  = csrMgr.ReadSTval(),
        .sstatus_= csrMgr.ReadSStatus(),
        .hartId_ = csrMgr.CPUid(), // NOLINT
    };
}

void SupervisorTrap::Init()
{
    auto &csrMgr= ::csr::Manager::Instance();
    csrMgr.WriteSTvec(std::bit_cast<uint64_t>(&s_trap_vector_base));
    csrMgr.WriteSScratch(0); // S-mode: sscratch==0 (U-mode will ArmUserScratch)
}

void SupervisorTrap::ArmUserScratch(HartScratch &scratch)
{
    ::csr::Manager::Instance().WriteSScratch(std::bit_cast<uint64_t>(&scratch));
}

void SupervisorTrap::SetTickHandler(tickHandler_u pHandler)
{
    g_tickHandler= pHandler;
}

void SupervisorTrap::SetIRQHandler(uint16_t irq, irqHandler_u pHandler)
{
    if(irq > G_MAX_IRQ) {
        return;
    }
    g_irqHandlers[irq]= pHandler;
}

void SupervisorTrap::SetReschedHook(reschedHook_u pHandler)
{
    g_reschedHook= pHandler;
}

void SupervisorTrap::RequestResched()
{
    g_hartState[hartIndex(::csr::Manager::CPUid())].reschedPending_= true;
}

[[noreturn]] void SupervisorTrap::panic(const Context &ctx, const char *pMsg)
{
    console().Printk("RVOS++: PANIC hart[",
                     dev::DEC(ctx.hartId_),
                     "]: ",
                     pMsg,
                     " scause=",
                     dev::DEC(ctx.Code()),
                     " (",
                     ExceptionName(ctx.Code()),
                     ")",
                     " sepc=",
                     dev::HEX(ctx.sepc_),
                     " stval=",
                     dev::HEX(ctx.stval_),
                     '\n');

    for(;;) {
        __asm__ volatile("wfi");
    }
}

void SupervisorTrap::OnTrap()
{
    const Context CTX= capture(); // stack-local: a switch inside a handler keeps this frame intact

    if(CTX.FromUser()) { // U->S arrives via s_trap_from_user until the process model exists
        panic(CTX, "U-mode trap reached S-mode dispatch without a process frame");
    }

    uint64_t returnEpc= CTX.sepc_;
    if(CTX.IsInterrupt()) {
        handleInterrupt(CTX);
    } else {
        returnEpc= handleException(CTX);
    }

    HartTrapState &hart= g_hartState[hartIndex(CTX.hartId_)];
    if(hart.reschedPending_) { // honour a deferred reschedule after sepc is settled
        hart.reschedPending_= false;
        if(g_reschedHook) {
            g_reschedHook(); // may switch away and back; CTX stays on this stack
        }
    }

    // Another task may have trapped while this one was switched out, so sepc
    // and sstatus must be restored from this frame before sret (xv6 kerneltrap).
    auto &csrMgr= ::csr::Manager::Instance();
    csrMgr.WriteSEpc(returnEpc);
    csrMgr.WriteSStatus(CTX.sstatus_);
}

void SupervisorTrap::handleExternal(const Context &ctx)
{
    auto &intc         = dts::board::ActiveIntc();
    const uint32_t HART= ctx.hartId_;

    const uint32_t IRQ= intc.Claim(HART);
    if(0 == IRQ) return;

    if(IRQ <= G_MAX_IRQ && g_irqHandlers[IRQ]) {
        g_irqHandlers[IRQ]();
    } else {
        console().Printk("IRQ: unhandled ", intc.Name(), " irq=", dev::DEC(IRQ), '\n'); // NOLINT
    }

    intc.Complete(HART, IRQ);
}

void SupervisorTrap::handleInterrupt(const Context &ctx)
{
    switch(static_cast<InterruptCause>(ctx.Code())) {
    case InterruptCause::SUPERVISOR_SOFTWARE: console().Printk("IRQ: ", InterruptName(ctx.Code()), " hart=", dev::DEC(ctx.hartId_), '\n'); break;
    case InterruptCause::SUPERVISOR_TIMER:    {
        ::csr::Manager::Instance().SetStimecmpIntervalTicks();
        if(g_tickHandler) {
            g_tickHandler();
        }
    } break;
    case InterruptCause::SUPERVISOR_EXTERNAL: handleExternal(ctx); break;
    case InterruptCause::COUNTER_OVERFLOW:    console().Printk("IRQ: ", InterruptName(ctx.Code()), " hart=", dev::DEC(ctx.hartId_), '\n'); break;
    default:                                  console().Printk("IRQ: unknown cause=", dev::DEC(ctx.Code()), " hart=", dev::DEC(ctx.hartId_), '\n'); break;
    }
}

uint64_t SupervisorTrap::handleException(const Context &ctx)
{
    switch(static_cast<SyncException>(ctx.Code())) {
    case SyncException::BREAKPOINT: {
        console().Printk("EXC: ", ExceptionName(ctx.Code()), " sepc=", dev::HEX(ctx.sepc_), '\n');
        return ctx.sepc_ + 4;
    }
    case SyncException::ECALL_FROM_U_MODE:
    case SyncException::ECALL_FROM_S_MODE: {
        console().Printk("EXC: ", ExceptionName(ctx.Code()), " sepc=", dev::HEX(ctx.sepc_), " stval=", dev::HEX(ctx.stval_), '\n');
        return ctx.sepc_ + 4;
    }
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
    case SyncException::HARDWARE_ERROR:        panic(ctx, "fatal sync exception");
    default:                                   panic(ctx, "unknown sync exception");
    }
}

} // namespace arch::trap

extern "C" void s_trap_handler()
{
    arch::trap::SupervisorTrap::OnTrap();
}

extern "C" void s_trap_from_user(arch::trap::HartScratch *pScratch)
{
    //(void)pScratch; // placeholder until U-mode processes exist: switch already done in asm
    dev::Console::Instance().Printk("RVOS++: PANIC: U-mode trap not implemented\n");

    for(;;) {
        __asm__ volatile("wfi");
    }
}
