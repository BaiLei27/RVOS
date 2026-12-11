#include "CSR/CSRManager.hh"
#include "Kernel/Kernel.hh"
#include "Platform/MemLayout.hh"
#include "Trap/Trap.hh"

int Kernel::boardInit()
{
    PdevMgr_= &dev::Manager::Instance();

    dts::qemu::BindIntc();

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

    arch::trap::SupervisorTrap::SetTickHandler(Kernel::onTimerTick);
    arch::trap::SupervisorTrap::SetIRQHandler(dts::qemu::g_uart0.IRQ(),
                                              Kernel::onUartIRQ);
    arch::trap::SupervisorTrap::Init();

    // StartSupervisorMode detects the boot path itself: under -bios none it
    // performs the M-mode setup and mret; under OpenSBI (os_start.S) it sees
    // the S-mode flag and calls the entry directly.
    arch::csr::Manager::Instance().StartSupervisorMode(Kernel::supervisorMain);
}

[[noreturn]] void Kernel::supervisorMain() noexcept
{
    uint64_t hart= arch::csr::Manager::CPUid();
    auto &intc   = dts::qemu::ActiveIntc();
    intc.InitHart(hart);
    intc.Enable(hart, dts::qemu::g_uart0.IRQ());
    dts::qemu::g_uart0.EnableRxIRQ();

    arch::csr::Manager::Instance().EnableInterrupts();
    dts::qemu::g_uart0.Puts("RVOS: UART RX IRQ via ");
    dts::qemu::g_uart0.Puts(intc.Name());
    dts::qemu::g_uart0.Puts("\n");

    for(;;) {
        __asm__ volatile("wfi" ::: "memory");
    }
}

void Kernel::onTimerTick() noexcept
{
    ++Kernel::Instance().TickCount_;
}

void Kernel::onUartIRQ() noexcept
{
    dts::qemu::g_uart0.HandleIRQ();
}
