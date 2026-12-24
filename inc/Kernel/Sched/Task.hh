/**
 * @file Task.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Kernel-thread control block and static stack pool (Phase 1).
 *
 * Phase 1 has no MMU and no process model: every Task is a kernel thread that
 * shares one address space. TCBs and stacks come from fixed-size static pools,
 * so Create() never allocates and cannot fail mid-schedule.
 *
 * @version 0.1
 * @ref Zephyr struct k_thread / z_thread_entry, xv6 struct proc
 * @date 26-12-23
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <array>

#include "Ctx/SchedContext.hh"

/// Task lifecycle states. Only READY/RUNNING/SLEEPING/BLOCKED are schedulable.
enum class TaskState : uint8_t {
    FREE    = 0, // slot unused, can be handed to Create()
    READY   = 1, // on a ready queue, waiting for CPU
    RUNNING = 2, // currently on a hart
    SLEEPING= 3, // waiting until WakeTick
    BLOCKED = 4, // waiting on an external event (Unblock / WaitQueue)
    DEAD    = 5, // exited, awaiting reap
};

/// One kernel thread. Fields are plain data; Scheduler owns all transitions.
struct Task {
    std::array<char, 16> name_ {}; // debug label
    sched::Context context_ {};    // callee-saved snapshot used by arch_ctx_switch
    Task *next_ {};                // intrusive ready-queue link
    Task *waitNext_ {};            // intrusive wait-queue link
    uint32_t wakeTick_ {};         // tick to wake from SLEEPING
    uint32_t sliceLeft_ {};        // remaining ticks in the current time slice
    TaskState state_;              // lifecycle state
    uint8_t priority_ {};          // lower value == higher priority
    bool preemptible_ {};          // false == cooperative (no tick preemption)
};

/// Fixed TCB + stack pool. S_MAX_TASKS caps the thread count; each slot owns an S_STACK_BYTES stack.
class TaskPool {
public:
    static constexpr uint32_t S_MAX_TASKS   = 16U;
    static constexpr uint32_t S_STACK_BYTES = 4U * 1024U;
    static constexpr uint32_t S_STACK_CANARY= 0xC0DEC0DEU;

private:
    std::array<Task, S_MAX_TASKS> Tasks_ {};
    std::array<std::array<uint8_t, S_STACK_BYTES>, S_MAX_TASKS> Stacks_ {};

public:
    TaskPool()                            = default;
    TaskPool(const TaskPool &)            = delete;
    TaskPool &operator= (const TaskPool &)= delete;

public:
    /// Reserve a FREE slot; returns nullptr when the pool is exhausted.
    [[nodiscard]] Task *Alloc();

    /// Total slot count of the pool.
    uint32_t Capacity() const;

    /// Slot index of a task handed out by Alloc().
    uint32_t IndexOf(const Task &task) const;

    /// Kernel stack top (16-byte aligned) for a pool slot index.
    uintptr_t StackTop(uint32_t slot);

    /// Write the overflow canary at the low end of a slot stack.
    void ArmCanary(uint32_t slot);

    /// True when the slot still holds its stack canary.
    [[nodiscard]] bool IsCanaryOk(uint32_t slot) const;

    /// True when every live slot still holds its stack canary.
    [[nodiscard]] bool IsAllCanariesOk() const;

    /// Recycle every DEAD slot back to FREE (called from the idle loop).
    void ReapDead();

    /// Task at a pool slot index.
    Task &At(uint32_t slot);
};

/// First resume target of a fresh task: turn on interrupts and call Entry. Declared for the trampoline; never called from C++.
extern "C" void task_trampoline();
