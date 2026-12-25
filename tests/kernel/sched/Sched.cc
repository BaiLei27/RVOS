#include "CSR/CSRManager.hh"
#include "Checks.hpp"
#include "Drivers/Intc/Plic.hh"
#include "Kernel/Sched/ReadyQueue.hh"
#include "Kernel/Sched/Scheduler.hh"
#include "Kernel/Sched/Task.hh"
#include "Kernel/Sched/WaitQueue.hh"
#include "Platform/Board.hh"
#include "Trap/Trap.hh"

namespace {

tst::Checks g_chk;

uint32_t g_highOrder {};
uint32_t g_lowOrder {};
uint32_t g_seq {};
uint32_t g_rrA {};
uint32_t g_rrB {};
uint32_t g_obs {};
uint32_t g_obsDuringCoop { 0xFFFF'FFFF };
uint32_t g_coopSpins {};
uint32_t g_slept {};
uint32_t g_unblocked {};
uint32_t g_waited {};
uint32_t g_createdHigh {};
uint32_t g_loadStop {};

WaitQueue g_waitQ {};
Task *g_pWaiter { nullptr };

void highTask()
{
    g_highOrder= ++g_seq;
    Scheduler::Instance().Exit();
}

void lowTask()
{
    g_lowOrder= ++g_seq;
    Scheduler::Instance().Exit();
}

void rrTaskA()
{
    const uint32_t START= Scheduler::Instance().TickCount();
    while(Scheduler::Instance().TickCount() < START + 3) {
        ++g_rrA;
    }
    Scheduler::Instance().Exit();
}

void rrTaskB()
{
    const uint32_t START= Scheduler::Instance().TickCount();
    while(Scheduler::Instance().TickCount() < START + 3) {
        ++g_rrB;
    }
    Scheduler::Instance().Exit();
}

void coopTask()
{
    const uint32_t START= Scheduler::Instance().TickCount();
    while(Scheduler::Instance().TickCount() < START + 2) {
        ++g_coopSpins;
    }
    g_obsDuringCoop= g_obs;
    Scheduler::Instance().Exit();
}

void observerTask()
{
    ++g_obs;
    Scheduler::Instance().Exit();
}

void sleeperTask()
{
    Scheduler::Instance().Sleep(2);
    g_slept= 1;
    Scheduler::Instance().Exit();
}

void waiterTask()
{
    Scheduler::Instance().Block();
    g_unblocked= 1;
    Scheduler::Instance().Exit();
}

void waitQueueTask()
{
    Scheduler::Instance().Wait(g_waitQ);
    g_waited= 1;
    Scheduler::Instance().Exit();
}

void exitNowTask()
{
    Scheduler::Instance().Exit();
}

void createdHighTask()
{
    g_createdHigh= 1;
    Scheduler::Instance().Exit();
}

void loadPeerTask()
{
    while(0 == g_loadStop) {
        Scheduler::Instance().Yield();
    }
    Scheduler::Instance().Exit();
}

void testReadyQueue(tst::Checks &chk)
{
    ReadyQueue queue;
    chk.Check(queue.IsEmpty(), "ready queue starts empty");
    chk.Check(ReadyQueue::S_PRIO_LEVELS == queue.HighestPriority(), "empty highest is sentinel");
    chk.Check(!queue.PopHighest(), "pop empty returns nullptr");

    Task high {};
    Task midA {};
    Task midB {};
    Task idle {};
    high.priority_= 4;
    midA.priority_= 16;
    midB.priority_= 16;
    idle.priority_= 31;

    queue.Push(idle);
    queue.Push(midA);
    queue.Push(high);
    queue.Push(midB);

    chk.Check(4 == queue.HighestPriority(), "highest ready priority is the lowest index");
    chk.Check(&high == queue.PopHighest(), "pop picks priority 4 before 16 and 31");
    chk.Check(&midA == queue.PopHighest(), "same-priority FIFO keeps first waiter");
    chk.Check(&midB == queue.PopHighest(), "same-priority FIFO keeps second waiter");
    chk.Check(&idle == queue.PopHighest(), "idle is last");
    chk.Check(queue.IsEmpty(), "queue empty after draining");
}

void testCreateGuards(tst::Checks &chk)
{
    chk.Check(!Scheduler::Instance().Create(nullptr, 16, "none"), "Create rejects null entry");
}

void testCreatePreempts(tst::Checks &chk)
{
    g_createdHigh= 0;
    chk.Check(Scheduler::Instance().Create(&createdHighTask, 4, "cHigh"), "create higher-priority task");
    chk.Check(1 == g_createdHigh, "Create ran the higher-priority task before returning");
}

void testPriorityPreempt(tst::Checks &chk)
{
    g_seq      = 0;
    g_highOrder= 0;
    g_lowOrder = 0;
    chk.Check(Scheduler::Instance().Create(&highTask, 4, "high"), "create high");
    chk.Check(Scheduler::Instance().Create(&lowTask, 20, "low"), "create low");
    Scheduler::Instance().Sleep(2);
    chk.Check(1 == g_highOrder, "higher priority ran first");
    chk.Check(2 == g_lowOrder, "lower priority ran after high");
}

void testRoundRobin(tst::Checks &chk)
{
    g_rrA= 0;
    g_rrB= 0;
    chk.Check(Scheduler::Instance().Create(&rrTaskA, 16, "rrA"), "create rrA");
    chk.Check(Scheduler::Instance().Create(&rrTaskB, 16, "rrB"), "create rrB");
    Scheduler::Instance().Sleep(2);
    chk.Check(g_rrA > 0, "rrA ran under time slice");
    chk.Check(g_rrB > 0, "rrB ran before rrA finished its window");
    Scheduler::Instance().Sleep(4);
}

void testCooperative(tst::Checks &chk)
{
    g_obs          = 0;
    g_obsDuringCoop= 0xFFFF'FFFF;
    g_coopSpins    = 0;
    chk.Check(Scheduler::Instance().Create(&coopTask, 16, "coop", false), "create coop");
    chk.Check(Scheduler::Instance().Create(&observerTask, 16, "obs"), "create observer");
    Scheduler::Instance().Sleep(4);
    chk.Check(g_coopSpins > 0, "cooperative task ran");
    chk.Check(0 == g_obsDuringCoop, "same-priority observer did not preempt cooperative task");
    chk.Check(1 == g_obs, "observer ran after cooperative task exited");
}

void testSleepWake(tst::Checks &chk)
{
    g_slept          = 0;
    const uint32_t T0= Scheduler::Instance().TickCount();
    chk.Check(Scheduler::Instance().Create(&sleeperTask, 16, "sleep"), "create sleeper");
    Scheduler::Instance().Sleep(3);
    chk.Check(1 == g_slept, "sleeper woke after delay");
    chk.Check(Scheduler::Instance().TickCount() >= T0 + 2, "sleep waited at least two ticks");
}

void testUnblockImmediate(tst::Checks &chk)
{
    g_unblocked  = 0;
    Task *pWaiter= Scheduler::Instance().Create(&waiterTask, 4, "block");
    chk.Check(pWaiter, "create blocker");
    Scheduler::Instance().Yield();
    chk.Check(TaskState::BLOCKED == pWaiter->state_, "waiter blocked");
    Scheduler::Instance().Unblock(*pWaiter);
    chk.Check(1 == g_unblocked, "thread-context Unblock switched immediately");
}

void testWaitQueue(tst::Checks &chk)
{
    g_waited = 0;
    g_pWaiter= Scheduler::Instance().Create(&waitQueueTask, 4, "wq");
    chk.Check(g_pWaiter, "create wait-queue task");
    Scheduler::Instance().Yield();
    chk.Check(!g_waitQ.IsEmpty(), "waiter is on the wait queue");
    Scheduler::Instance().WakeOne(g_waitQ);
    chk.Check(1 == g_waited, "WakeOne resumed the waiter");
    chk.Check(g_waitQ.IsEmpty(), "wait queue empty after wake");
}

void testExitReap(tst::Checks &chk)
{
    Scheduler::Instance().ReapDead();
    constexpr uint32_t EXTRA= 8;
    for(uint32_t i= 0; i < EXTRA; ++i) {
        chk.Check(Scheduler::Instance().Create(&exitNowTask, 16, "exit"), "create exiting task");
    }
    Scheduler::Instance().Sleep(3);
    Task *pAgain= Scheduler::Instance().Create(&exitNowTask, 16, "again");
    chk.Check(pAgain, "Create succeeds after Exit/reap");
    Scheduler::Instance().Sleep(2);
}

void testStacks(tst::Checks &chk)
{
    chk.Check(Scheduler::Instance().IsStacksOk(), "stack canaries intact");
}

void runLoad()
{
    constexpr uint32_t YIELDS= 1000;
    g_loadStop               = 0;
    Scheduler::Instance().ReapDead();
    Task *pPeer= Scheduler::Instance().Create(&loadPeerTask, 8, "load");
    if(!pPeer) {
        std::println("LOAD: skip, no slot for peer");
        return;
    }

    Scheduler::Instance().Yield(); // let the peer start

    const uint64_t T0= csr::Manager::Instance().ReadTime();
    for(uint32_t i= 0; i < YIELDS; ++i) {
        Scheduler::Instance().Yield();
    }
    const uint64_t T1= csr::Manager::Instance().ReadTime();
    g_loadStop       = 1;
    Scheduler::Instance().Yield();

    const uint64_t DELTA= T1 - T0;
    std::println("LOAD: yields={} time_delta={} cycles_per_yield={}",
                 YIELDS,
                 DELTA,
                 YIELDS == 0 ? 0 : DELTA / YIELDS);
}

void runnerTask()
{
    auto &chk= g_chk;
    std::println("=== scheduler tests ===");

    testCreatePreempts(chk);
    Scheduler::Instance().ReapDead();
    testPriorityPreempt(chk);
    Scheduler::Instance().ReapDead();
    testRoundRobin(chk);
    Scheduler::Instance().ReapDead();
    testCooperative(chk);
    Scheduler::Instance().ReapDead();
    testSleepWake(chk);
    Scheduler::Instance().ReapDead();
    testUnblockImmediate(chk);
    Scheduler::Instance().ReapDead();
    testWaitQueue(chk);
    Scheduler::Instance().ReapDead();
    testExitReap(chk);
    testStacks(chk);

    std::println("=== scheduler load ===");
    runLoad();

    chk.Exit("Sched Test");
}

void onTick() noexcept
{
    Scheduler::Instance().OnTick();
}

void schedTestMain()
{
    auto hart = csr::Manager::CPUid();
    auto &intc= dts::board::ActiveIntc();
    intc.InitHart(hart);

    csr::Manager::Instance().EnableInterrupts();

    testReadyQueue(g_chk);
    testCreateGuards(g_chk);

    if(!Scheduler::Instance().Create(&runnerTask, 8, "runner")) {
        g_chk.Check(false, "create runner");
        g_chk.Exit("Sched Test");
    }

    Scheduler::Instance().Start();
    __builtin_unreachable();
}

} // namespace

int main()
{
    dts::board::BindIntc();
    if(dts::board::BindConsole() != 0) {
        return -1;
    }

    arch::trap::SupervisorTrap::SetTickHandler(onTick);
    arch::trap::SupervisorTrap::SetReschedHook(Scheduler::ReschedHook);
    arch::trap::SupervisorTrap::Init();

    csr::Manager::Instance().StartSupervisorMode(schedTestMain);
    return 0;
}
