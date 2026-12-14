#include "CSR/CSRManager.hh"
#include "Trap/Trap.hh"
#include "Platform/Board.hh"
#include "Kernel/Kernel.hh"

int Kernel::boardInit()
{
    PdevMgr_= &dev::Manager::Instance();

    if(dts::board::RegisterDevices(*PdevMgr_) != 0) {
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

    for(char c: std::string_view { "RVOS: NS16550 (uart0) ready\n" }) {
        if(uart.PutChar(static_cast<uint8_t>(c)) != 0) {
            return -1;
        }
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
    arch::trap::SupervisorTrap::SetTickHandler(Kernel::OnTimerTick);
    arch::trap::SupervisorTrap::Init();
    arch::csr::Manager::Instance().StartSupervisorMode(Kernel::SupervisorMain);
}

void Kernel::SupervisorMain() noexcept
{
    // Running in S-mode: enable delegated interrupts, then idle.
    arch::csr::Manager::Instance().EnableInterrupts();
    for(;;) {
        __asm__ volatile("wfi" ::: "memory");
    }
}

void Kernel::OnTimerTick() noexcept
{
    ++Kernel::Instance().TickCount_;
}
