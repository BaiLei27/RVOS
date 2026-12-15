#include "CSR/CSRManager.hh"
#include "Drivers/Intc/Plic.hh"
#include "Kernel/Kernel.hh"
#include "Platform/Board.hh"
#include "Trap/Trap.hh"

int Kernel::boardInit()
{
    PdevMgr_= &dev::Manager::Instance();

    dts::board::BindIntc();

    if(dts::board::RegisterDevices(*PdevMgr_) != 0) {
        return -1;
    }

    // Route kernel/trap output through the registered console, not a concrete driver.
    // Set before InitAll so a fault during device init still prints through panic.
    if(PdevMgr_->SetConsole("uart0") != 0) {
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

    dev::Handle uart= dev::Manager::Instance().FindHandle("uart0");
    if(!uart) {
        return -1;
    }

    dev::Manager::Instance().Console().Print("RVOS: NS16550 (uart0) ready\n");

    Ready_= true;
    return 0;
}

int Kernel::Run()
{
    if(init() != 0) {
        return -1;
    }

    arch::trap::SupervisorTrap::SetTickHandler(Kernel::onTimerTick);
    arch::trap::SupervisorTrap::SetIRQHandler(dts::board::Uart0().IRQ(),
                                              Kernel::onUartIRQ);
    arch::trap::SupervisorTrap::Init();

    // Privilege path is compile-time (RVOS_BOOT_OPENSBI), not a runtime flag.
    arch::csr::Manager::Instance().StartSupervisorMode(Kernel::supervisorMain);
}

[[noreturn]] void Kernel::supervisorMain()
{
    uint64_t hart= arch::csr::Manager::CPUid();
    auto &intc   = dts::board::ActiveIntc();
    intc.InitHart(hart);
    intc.Enable(hart, dts::board::Uart0().IRQ());
    dts::board::Uart0().EnableRxIRQ();

    arch::csr::Manager::Instance().EnableInterrupts();
    dev::Manager::Instance().Console().Print("RVOS: UART RX IRQ via ", intc.Name(), "\n");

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
    dts::board::Uart0().HandleIRQ();
}
