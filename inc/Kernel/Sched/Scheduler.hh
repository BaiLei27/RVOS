/**
 * @file Scheduler.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Single-hart priority preemptive scheduler for kernel threads (Phase 1).
 *
 * Policy: strict priority, with same-priority round-robin. A running task is
 * preempted when a higher-priority task becomes ready or, for preemptible
 * tasks, when another task shares its priority and the time slice is gone.
 * Cooperative tasks run until they yield, block or exit.
 *
 * IRQ handlers request a deferred reschedule at trap exit. Thread-context
 * wakeups switch immediately when the woken task outranks the caller.
 *
 * @version 0.1
 * @ref Zephyr z_swap / k_sched, xv6 yield()/sched()
 * @date 26-12-23
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <string_view>

#include "Kernel/Sched/ReadyQueue.hh"
#include "Kernel/Sched/Task.hh"
#include "Kernel/Sched/WaitQueue.hh"
#include "Util/ISingleton.hpp"

class Scheduler: public ISingleton<Scheduler> {
public:
    using ISingleton<Scheduler>::ISingleton;

    /// Default same-priority quantum, in ticks. One tick keeps the previous RR cadence.
    static constexpr uint32_t S_DEFAULT_SLICE= 1;

private:
    TaskPool Pool_;
    ReadyQueue Ready_;
    sched::Context BootContext_ {}; // saved when Start() leaves the boot context
    Task *PCurrent_ {}, *PIdle_ {};
    uint32_t TickCount_ {};
    bool HasStarted_ {};

public:
    /**
     * @brief Reserve a slot and make a READY task; returns nullptr when the pool is full.
     *        After Start(), a higher-priority task may run before this returns.
     * @param pEntry
     * @param priority
     * @param name
     * @param isPreemptible
     * @return Task*
     */
    [[nodiscard]] Task *Create(void (*pEntry)(), uint8_t priority, std::string_view name, bool isPreemptible= true);

    /// Create the idle task and hand the CPU to the highest-priority ready task. does not return: the caller becomes the abandoned boot context.
    void Start();

    /// Tick accounting + wake sleepers; requests a preemption when warranted.
    void OnTick();

    /// Deferred decision point run at trap exit; switches only if warranted.
    void Reschedule();

    /// Free-function thunk matching Trap's void(*)() noexcept hook signature.
    static void ReschedHook() noexcept;

    void Yield();
    void Sleep(uint32_t ticks);
    void Block();
    void Unblock(Task &task);
    void Wait(WaitQueue &queue);
    void WakeOne(WaitQueue &queue);
    void WakeAll(WaitQueue &queue);
    [[noreturn]] void Exit();

    /// Recycle DEAD slots back to FREE; called from the idle loop.
    void ReapDead();
    Task *Current();
    uint32_t TickCount() const;
    /// True when every live task stack still holds its overflow canary.
    [[nodiscard]] bool IsStacksOk() const;

private:
    Task *pickNext();
    void schedule(); // pick + switch; caller holds the IRQ lock
    void enqueue(Task &task);
    void blockCurrent(TaskState state);
    [[nodiscard]] bool isPreemptNeeded(const Task &running) const;
    void readyAndMaybeSwitch(Task &task, uint64_t savedSstatus);
    void checkStacks();
    [[nodiscard]] static bool isFromThread(uint64_t savedSstatus);
    static uint64_t lockIRQ();
    static void unlockIRQ(uint64_t savedSstatus);
    static void startCurrent();
    [[noreturn]] static void onThreadReturn();
};
