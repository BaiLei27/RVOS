#include <cstdint>

#include "Device/Console.hpp"
#include "Kernel/Sched/Scheduler.hh"
#include "Kernel/Sched/Task.hh"

Task *TaskPool::Alloc()
{
    for(uint32_t i= 0; i < S_MAX_TASKS; ++i) {
        if(TaskState::FREE == Tasks_[i].state_) {
            Tasks_[i]       = Task {};
            Tasks_[i].state_= TaskState::BLOCKED; // claim the slot before Create publishes READY
            ArmCanary(i);
            return &Tasks_[i];
        }
    }
    return nullptr;
}

uint32_t TaskPool::Capacity() const
{
    return S_MAX_TASKS;
}

uintptr_t TaskPool::StackTop(uint32_t slot)
{
    const auto BASE= reinterpret_cast<uintptr_t>(Stacks_[slot].data()); // top is the highest slot address, 16-byte aligned
    return (BASE + S_STACK_BYTES) & ~static_cast<uintptr_t>(0xF);
}

void TaskPool::ArmCanary(uint32_t slot)
{
    auto *pCanary= reinterpret_cast<uint32_t *>(Stacks_[slot].data());
    *pCanary     = S_STACK_CANARY;
}

bool TaskPool::IsCanaryOk(uint32_t slot) const
{
    if(slot >= S_MAX_TASKS) {
        return false;
    }
    const auto *pCanary= reinterpret_cast<const uint32_t *>(Stacks_[slot].data());
    return S_STACK_CANARY == *pCanary;
}

bool TaskPool::IsAllCanariesOk() const
{
    for(uint32_t i= 0; i < S_MAX_TASKS; ++i) {
        if(TaskState::FREE == Tasks_[i].state_) {
            continue;
        }
        if(!IsCanaryOk(i)) {
            return false;
        }
    }
    return true;
}

uint32_t TaskPool::IndexOf(const Task &task) const
{
    return static_cast<uint32_t>(&task - Tasks_.data());
}

void TaskPool::ReapDead()
{
    for(uint32_t i= 0; i < S_MAX_TASKS; ++i) {
        if(TaskState::DEAD == Tasks_[i].state_) {
            Tasks_[i]= Task {};
        }
    }
}

Task &TaskPool::At(uint32_t slot)
{
    return Tasks_[slot];
}

extern "C" void task_on_return()
{
    dev::Console::Instance().Printk("SCHED: task entry returned, exiting\n"); // entry returned: report and exit
    Scheduler::Instance().Exit();
    __builtin_unreachable();
}
