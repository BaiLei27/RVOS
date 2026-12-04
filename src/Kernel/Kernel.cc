#include "CSR/CSRManager.hh"
#include "IRQ/Plic.hh"
#include "Trap/Trap.hh"
#include "Platform/MemLayout.hh"
#include "Kernel/Kernel.hh"

int Kernel::boardInit()
{
    PdevMgr_= &dev::Manager::Instance();

    if(PdevMgr_->Register(dev::Handle { dts::qemu::g_uart0 }) != 0) {
        return -1;
    }
    if(PdevMgr_->InitAll() != 0) {
        return -1;
    }
    return 0;
}

int Kernel::init()
{
    if(Ready_) {
        return 0;
    }

    if(boardInit() != 0) {
        return -1;
    }

    if(!dev::Manager::Instance().FindHandle("uart0")) {
        return -1;
    }

    if(dts::qemu::g_uart0.Puts("RVOS: NS16550 (uart0) ready\n") != 0) {
        return -1;
    }

    Ready_= true;
    return 0;
}

int Kernel::Run()
{
    if(init() != 0) {
        return -1;
    }

    // Install the S-mode trap vector, register the timer tick hook, then
    // drop from M-mode into S-mode. StartSupervisorMode does not return.
    arch::trap::SupervisorTrap::SetTickHandler(Kernel::onTimerTick);
    arch::trap::SupervisorTrap::SetIrqHandler(dts::qemu::G_UART0_IRQ, Kernel::onUartIrq);
    arch::trap::SupervisorTrap::Init();
    arch::csr::Manager::Instance().StartSupervisorMode(Kernel::supervisorMain);
}

void Kernel::supervisorMain() noexcept
{
    arch::irq::Plic::InitHart();
    arch::irq::Plic::Enable(dts::qemu::G_UART0_IRQ);
    dts::qemu::g_uart0.EnableRxIrq();

    // Running in S-mode: enable delegated interrupts, then idle.
    arch::csr::Manager::Instance().EnableInterrupts();
    dts::qemu::g_uart0.Puts("RVOS: UART RX IRQ enabled\n");
    for(;;) {
        __asm__ volatile("wfi" ::: "memory");
    }
}

void Kernel::onTimerTick() noexcept
{
    ++Kernel::Instance().TickCount_;
}

void Kernel::onUartIrq() noexcept
{
    dts::qemu::g_uart0.HandleIrq();
}
