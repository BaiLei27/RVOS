#include "CSR/CSRManager.hh"
#include "Device/Console.hpp"
#include "Kernel/Sched/Scheduler.hh"
#include "Kernel/Sched/Task.hh"
#include "Kernel/Sched/WaitQueue.hh"
#include "Trap/Trap.hh"

namespace {
constexpr uint8_t G_PRIO_IDLE  = ReadyQueue::S_PRIO_LEVELS - 1; // lowest priority
constexpr uint8_t G_PRIO_NORMAL= 16;
} // namespace

/// Idle thread entry; defined below and registered by Start().
extern "C" void sched_idle_entry();

void Scheduler::ReschedHook() noexcept
{
    Instance().Reschedule();
}

Task *Scheduler::Current()
{
    return PCurrent_;
}

uint32_t Scheduler::TickCount() const
{
    return TickCount_;
}

bool Scheduler::IsStacksOk() const
{
    return Pool_.IsAllCanariesOk();
}

uint64_t Scheduler::lockIRQ()
{
    return csr::Manager::SaveAndDisableInterrupts();
}

void Scheduler::unlockIRQ(uint64_t savedSstatus)
{
    csr::Manager::Instance().RestoreInterrupts(savedSstatus);
}

bool Scheduler::isFromThread(uint64_t savedSstatus)
{
    return 0 != (savedSstatus & static_cast<uint64_t>(csr::SStatus::SIE));
}

Task *Scheduler::Create(void (*pEntry)(), uint8_t priority, std::string_view name, bool isPreemptible)
{
    if(!pEntry) return nullptr;

    const uint64_t SAVED= lockIRQ();
    Task *pTask         = Pool_.Alloc();
    if(!pTask) {
        unlockIRQ(SAVED);
        return nullptr;
    }

    const uint32_t SLOT  = Pool_.IndexOf(*pTask);
    pTask->priority_     = priority < ReadyQueue::S_PRIO_LEVELS ? priority : G_PRIO_NORMAL;
    pTask->isPreemptible_= isPreemptible;
    pTask->wakeTick_     = 0;
    pTask->sliceLeft_    = S_DEFAULT_SLICE;
    pTask->next_         = nullptr;
    pTask->waitNext_     = nullptr;
    name.copy(pTask->name_.data(), name.size());

    // Seed the context so the first arch_ctx_switch resumes at startCurrent
    // on this task's own stack. The entry lives on the TCB, not in s0.
    pTask->pEntry_     = pEntry;
    pTask->context_    = sched::Context {};
    pTask->context_.ra_= reinterpret_cast<uint64_t>(Scheduler::startCurrent);
    pTask->context_.sp_= Pool_.StackTop(SLOT);

    // Same ready/preempt path as Unblock: a higher-priority task may run
    // before Create() returns to a started thread.
    readyAndMaybeSwitch(*pTask, SAVED);
    unlockIRQ(SAVED);
    return pTask;
}

void Scheduler::enqueue(Task &task)
{
    task.state_= TaskState::READY;
    Ready_.Push(task);
}

void Scheduler::Start()
{
    if(HasStarted_) {
        return;
    }
    HasStarted_= true;

    PIdle_= Create(&sched_idle_entry, G_PRIO_IDLE, "idle", false); // lowest priority, cooperative, never exits
    if(!PIdle_) {
        dev::Console::Instance().Printk("SCHED: no slot for idle task\n");
        for(;;) {
            __asm__ volatile("wfi");
        }
    }

    const uint64_t SAVED= lockIRQ(); // Run the first task; the boot context is parked in BootContext_ forever.
    Task *pNext         = pickNext();
    if(!pNext) {
        unlockIRQ(SAVED);
        return;
    }
    PCurrent_        = pNext;
    pNext->state_    = TaskState::RUNNING;
    pNext->sliceLeft_= S_DEFAULT_SLICE;
    arch_ctx_switch(&BootContext_, &pNext->context_);

    unlockIRQ(SAVED); // Reached only if a task ever switches back to the boot context (never).
}

Task *Scheduler::pickNext()
{
    Task *pNext= Ready_.PopHighest();
    return pNext ? pNext : PIdle_;
}

bool Scheduler::isPreemptNeeded(const Task &running) const
{
    if(TaskState::RUNNING != running.state_) { // not RUNNING (blocked/exited/yielded): always switch
        return true;
    }

    const uint32_t TOP= Ready_.HighestPriority();
    if(ReadyQueue::S_PRIO_LEVELS == TOP) {
        return false; // nothing else ready
    }

    if(TOP < running.priority_) return true; // Higher priority ready: always preempt.

    return running.isPreemptible_ // same priority: switch only after the slice ends
        && (TOP == running.priority_)
        && (0 == running.sliceLeft_);
}

void Scheduler::checkStacks()
{
    if(Pool_.IsAllCanariesOk()) {
        return;
    }
    dev::Console::Instance().Printk("SCHED: stack overflow\n");
    for(;;) {
        __asm__ volatile("wfi");
    }
}

void Scheduler::schedule()
{
    checkStacks();

    Task *pPrev= PCurrent_;
    Task *pNext= pickNext();

    if(!pNext) return;

    if(pNext == pPrev) {
        // No switch: the previous task keeps the CPU. Yield/preempt may have
        // queued it as READY; restore RUNNING so it is not double-scheduled.
        if(TaskState::READY == pPrev->state_) {
            pPrev->state_= TaskState::RUNNING;
        }
        return;
    }

    // The caller has already placed pPrev into its target state (READY when
    // preempted, SLEEPING/BLOCKED/DEAD otherwise); do not overwrite it here.
    PCurrent_        = pNext;
    pNext->state_    = TaskState::RUNNING;
    pNext->sliceLeft_= S_DEFAULT_SLICE;

    auto *pCtx= pPrev ? &pPrev->context_ : &BootContext_;
    arch_ctx_switch(pCtx, &pNext->context_);

    checkStacks(); // When this task is resumed later, control returns here.
}

void Scheduler::Reschedule()
{
    if(!HasStarted_) return;

    const uint64_t SAVED= lockIRQ();
    if(PCurrent_ && isPreemptNeeded(*PCurrent_)) {
        if(TaskState::RUNNING == PCurrent_->state_) {
            enqueue(*PCurrent_); // running task stays READY on the queue while switched out
        }
        schedule();
    }
    unlockIRQ(SAVED);
}

void Scheduler::OnTick()
{
    const uint64_t SAVED= lockIRQ();
    ++TickCount_;

    const uint32_t NOW= TickCount_; // wake every sleeper whose deadline has passed
    for(uint32_t i= 0; i < Pool_.Capacity(); ++i) {
        Task &task= Pool_.At(i);
        if(TaskState::SLEEPING == task.state_ && static_cast<int32_t>(NOW - task.wakeTick_) >= 0) {
            enqueue(task);
        }
    }

    if(PCurrent_ && PCurrent_->isPreemptible_ && PCurrent_->sliceLeft_ > 0) {
        --PCurrent_->sliceLeft_;
    }

    if(PCurrent_ && isPreemptNeeded(*PCurrent_)) { // defer reschedule to trap exit when policy demands it
        trap::SupervisorTrap::RequestResched();
    }
    checkStacks();
    unlockIRQ(SAVED);
}

void Scheduler::Yield()
{
    if(!HasStarted_) {
        return;
    }
    const uint64_t SAVED= lockIRQ();
    if(PCurrent_ && TaskState::RUNNING == PCurrent_->state_) {
        enqueue(*PCurrent_);
    }
    schedule();
    unlockIRQ(SAVED);
}

void Scheduler::blockCurrent(TaskState state)
{
    const uint64_t SAVED= lockIRQ();
    if(PCurrent_) {
        PCurrent_->state_= state;
        schedule();
    }
    unlockIRQ(SAVED);
}

void Scheduler::Sleep(uint32_t ticks)
{
    if(!HasStarted_ || 0 == ticks) {
        return;
    }
    const uint64_t SAVED= lockIRQ();
    if(PCurrent_) {
        PCurrent_->wakeTick_= TickCount_ + ticks;
        PCurrent_->state_   = TaskState::SLEEPING;
        schedule();
    }
    unlockIRQ(SAVED);
}

void Scheduler::Block()
{
    if(!HasStarted_) {
        return;
    }
    blockCurrent(TaskState::BLOCKED);
}

void Scheduler::readyAndMaybeSwitch(Task &task, uint64_t savedSstatus)
{
    enqueue(task);
    if(!HasStarted_ || !PCurrent_ || !isPreemptNeeded(*PCurrent_)) {
        return;
    }

    if(isFromThread(savedSstatus)) {
        if(TaskState::RUNNING == PCurrent_->state_) {
            enqueue(*PCurrent_);
        }
        schedule();
        return;
    }

    trap::SupervisorTrap::RequestResched();
}

void Scheduler::Unblock(Task &task)
{
    const uint64_t SAVED= lockIRQ();
    if(TaskState::BLOCKED == task.state_) {
        readyAndMaybeSwitch(task, SAVED);
    }
    unlockIRQ(SAVED);
}

void Scheduler::Wait(WaitQueue &queue)
{
    if(!HasStarted_ || !PCurrent_) {
        return;
    }

    const uint64_t SAVED= lockIRQ();
    PCurrent_->state_   = TaskState::BLOCKED;
    queue.Push(*PCurrent_);
    schedule();
    unlockIRQ(SAVED);
}

void Scheduler::WakeOne(WaitQueue &queue)
{
    const uint64_t SAVED= lockIRQ();
    Task *pTask         = queue.Pop();
    if(pTask && TaskState::BLOCKED == pTask->state_) {
        readyAndMaybeSwitch(*pTask, SAVED);
    }
    unlockIRQ(SAVED);
}

void Scheduler::WakeAll(WaitQueue &queue)
{
    const uint64_t SAVED= lockIRQ();
    Task *pTask         = queue.Pop();
    while(pTask) {
        Task *pNext= queue.Pop();
        if(TaskState::BLOCKED == pTask->state_) {
            enqueue(*pTask);
        }
        pTask= pNext;
    }

    if(HasStarted_ && PCurrent_ && isPreemptNeeded(*PCurrent_)) {
        if(isFromThread(SAVED)) {
            if(TaskState::RUNNING == PCurrent_->state_) {
                enqueue(*PCurrent_);
            }
            schedule();
        } else {
            trap::SupervisorTrap::RequestResched();
        }
    }
    unlockIRQ(SAVED);
}

void Scheduler::ReapDead()
{
    const uint64_t SAVED= lockIRQ();
    Pool_.ReapDead();
    unlockIRQ(SAVED);
}

[[noreturn]] void Scheduler::Exit()
{
    const uint64_t SAVED= lockIRQ();
    if(PCurrent_) {
        PCurrent_->state_= TaskState::DEAD;
        schedule();
    }
    unlockIRQ(SAVED); // no task left to run: park the hart
    for(;;) {
        __asm__ volatile("wfi");
    }
}

void Scheduler::startCurrent()
{

    csr::Manager::Instance().EnableInterrupts(); // Fresh threads resume here from arch_ctx_switch with IRQs still off.

    Task *pTask= Instance().Current();
    if(pTask && pTask->pEntry_) {
        pTask->pEntry_();
    }
    onThreadReturn();
}

[[noreturn]] void Scheduler::onThreadReturn()
{
    dev::Console::Instance().Printk("SCHED: task entry returned, exiting\n"); // entry returned: report and exit
    Instance().Exit();
}

extern "C" void sched_idle_entry()
{
    auto &sched= Scheduler::Instance();
    for(;;) {
        sched.ReapDead(); // recycle exited DEAD slots so Create() can reuse them
        __asm__ volatile("wfi" ::: "memory");
        sched.Reschedule(); // wfi returns on any interrupt; a tick may have made real work ready
    }
}
