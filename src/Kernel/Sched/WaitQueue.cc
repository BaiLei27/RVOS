#include "Kernel/Sched/Task.hh"
#include "Kernel/Sched/WaitQueue.hh"

bool WaitQueue::IsEmpty() const
{
    return nullptr == Head_;
}

void WaitQueue::Push(Task &task)
{
    task.waitNext_= nullptr;
    if(!Tail_) {
        Head_= &task;
    } else {
        Tail_->waitNext_= &task;
    }
    Tail_= &task;
}

Task *WaitQueue::Pop()
{
    Task *pTask= Head_;
    if(!pTask) {
        return nullptr;
    }
    Head_= pTask->waitNext_;
    if(!Head_) {
        Tail_= nullptr;
    }
    pTask->waitNext_= nullptr;
    return pTask;
}
