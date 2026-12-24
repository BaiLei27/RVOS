/**
 * @file WaitQueue.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Intrusive FIFO wait queue for kernel-thread blocking (xv6 sleep/wakeup).
 *
 * A waiter leaves the ready queue until the scheduler wakes it. This object
 * only stores the waiter list; all state transitions and the block/wake policy
 * live in Scheduler, which drives push()/pop() under the IRQ lock.
 *
 * @version 0.4
 * @ref xv6 sleep()/wakeup(), Zephyr k_queue / wait_q
 * @date 26-12-24
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

struct Task;

class WaitQueue {
private:
    Task *Head_ {}, *Tail_ {};

public:
    WaitQueue()                             = default;
    WaitQueue(const WaitQueue &)            = delete;
    WaitQueue &operator= (const WaitQueue &)= delete;

public:
    /// Append a waiter to the tail (caller holds the IRQ lock).
    void Push(Task &task);

    /// Detach and return the oldest waiter, or nullptr when empty.
    [[nodiscard]] Task *Pop();

    [[nodiscard]] bool IsEmpty() const;
};
