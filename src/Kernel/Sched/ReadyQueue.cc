#include <bit>
#include <cstdint>

#include "Kernel/Sched/ReadyQueue.hh"
#include "Kernel/Sched/Task.hh"

bool ReadyQueue::IsEmpty() const
{
    return 0U == Bitmap_;
}

uint32_t ReadyQueue::HighestPriority() const
{
    return 0U == Bitmap_ ? S_PRIO_LEVELS : std::countr_zero(Bitmap_);
}

void ReadyQueue::Push(Task &task)
{
    const uint32_t PRIO= task.priority_;
    if(PRIO >= S_PRIO_LEVELS) {
        return;
    }

    task.next_  = nullptr;
    Task *&pLink= Tails_[PRIO] ? Tails_[PRIO]->next_ : Heads_[PRIO]; // append to tail, or seed head when empty
    pLink       = &task;
    Tails_[PRIO]= &task;
    Bitmap_|= (1U << PRIO);
}

Task *ReadyQueue::PopHighest()
{
    if(0U == Bitmap_) return nullptr;

    const uint32_t PRIO= std::countr_zero(Bitmap_); // lowest set bit wins: index 0 beats index 31
    Task *pTask        = Heads_[PRIO];
    if(!pTask) {
        Bitmap_&= ~(1U << PRIO);
        return nullptr;
    }

    Heads_[PRIO]= pTask->next_;
    if(!Heads_[PRIO]) {
        Tails_[PRIO]= nullptr;
        Bitmap_&= ~(1U << PRIO);
    }
    pTask->next_= nullptr;
    return pTask;
}
