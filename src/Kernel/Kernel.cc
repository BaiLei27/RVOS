#include "CSR/CSRManager.hh"
#include "Device/Console.hpp"
#include "Drivers/Intc/Plic.hh"
#include "Kernel/IRQ/Irq.hh"
#include "Kernel/Kernel.hh"
#include "Kernel/Sched/Scheduler.hh"
#include "Platform/Board.hh"
#include "Trap/Trap.hh"

namespace {

// OpenSBI-style boot banner: "RVOS" + two plus signs (same glyph height).
constexpr std::string_view G_RVOS_BANNER= R"(
 _____ __      ______   _____      _     _
 |  __ \ \    / / __ \ / ____|    | |   | |
 | |__) \ \  / / |  | | (___   ___| |___| |___
 |  _  / \ \/ /| |  | |\___ \ |___   ___   ___|
 | | \ \  \  / | |__| |____) |    | |   | |
 |_|  \_\  \/   \____/|_____/     |_|   |_|
)";

} // namespace

int Kernel::boardInit()
{
    dts::board::BindIntc();

    // Route kernel/trap output through the console, not a concrete driver.
    // BindConsole binds before Init so a fault during init still prints via panic.
    if(dts::board::BindConsole() != 0) {
        return -1;
    }
    return 0;
}

int Kernel::init()
{
    if(IsReady_) {
        return 0;
    }

    if(boardInit() != 0) {
        return -1;
    }

    dev::Console::Instance().Printk("RVOS++: NS16550 (uart0) ready\n");

    IsReady_= true;
    return 0;
}

int Kernel::Run()
{
    if(init() != 0) {
        return -1;
    }

    trap::SupervisorTrap::SetTickHandler(Kernel::onTimerTick);
    trap::SupervisorTrap::SetExternalIrqHook(irq::Registry::Handle);
    trap::SupervisorTrap::SetReschedHook(Scheduler::ReschedHook); // trap exit hands control to the scheduler
    trap::SupervisorTrap::Init();

    // Privilege path is compile-time (RVOS_BOOT_OPENSBI), not a runtime flag.
    csr::Manager::Instance().StartSupervisorMode(Kernel::supervisorMain);
}

[[noreturn]] void Kernel::supervisorMain()
{
    auto hart = csr::Manager::CPUid();
    auto &intc= dts::board::ActiveIntc();
    intc.InitHart(hart);
    if(!irq::Registry::Request(dts::board::Uart0().IRQ(), Kernel::onUartIRQ)) {
        dev::Console::Instance().Printk("RVOS++: PANIC: UART IRQ request failed\n");
        for(;;) {
            __asm__ volatile("wfi");
        }
    }
    dts::board::Uart0().EnableRxIRQ();

    csr::Manager::Instance().EnableInterrupts();
    auto &cons= dev::Console::Instance();
    cons.Printk('\n', G_RVOS_BANNER, '\n');
    cons.Printk("RVOS++: UART RX IRQ via ", intc.Name(), "\n"); // NOLINT

    cons.SetPrompt("rvos++> "); // first prompt; Intr reprints after each Enter

    std::ignore= Scheduler::Instance().Create(Kernel::demoTaskA, 16, "demoA"); // demo threads round-robin on each tick
    std::ignore= Scheduler::Instance().Create(Kernel::demoTaskB, 15, "demoB");

    Scheduler::Instance().Start(); // hand the CPU to the scheduler; boot context is parked forever

    __builtin_unreachable();
}

void Kernel::onTimerTick() noexcept
{
    ++Kernel::Instance().TickCount_;
    Scheduler::Instance().OnTick();
}

void Kernel::demoTaskA()
{
    for(uint32_t n= 0; n < 32; ++n) {
        dev::Console::Instance().Printk("A", dev::DEC(n), '\n');
        Scheduler::Instance().Sleep(1); // wake next tick; cadence follows the tick rate
    }
}

void Kernel::demoTaskB()
{
    for(uint32_t n= 0; n < 16; ++n) {
        dev::Console::Instance().Printk("B", dev::DEC(n), '\n');
        Scheduler::Instance().Sleep(2); // offset from A so the interleave is visible
    }
}

void Kernel::onUartIRQ() noexcept
{
    dts::board::Uart0().HandleIRQ();
}
