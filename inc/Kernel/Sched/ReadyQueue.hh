/**
 * @file ReadyQueue.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Per-priority FIFO ready queues with an O(1) highest-priority pick.
 *
 * One intrusive FIFO head/tail per priority plus a ready bitmap. Priority 0 is
 * the highest priority and occupies bit 0, so the winner is the lowest set bit
 * (`std::countr_zero`). Tick cost stays independent of the level count.
 *
 * @version 0.4
 * @ref Zephyr _priq_rb, xv6 runnable array
 * @date 26-12-24
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <array>
#include <cstdint>

struct Task;

class ReadyQueue {
public:
    static constexpr uint32_t S_PRIO_LEVELS= 32U; // Priority levels; index 0 is highest priority.

private:
    std::array<Task *, S_PRIO_LEVELS> Heads_ {};
    std::array<Task *, S_PRIO_LEVELS> Tails_ {};
    uint32_t Bitmap_ {};

public:
    ReadyQueue()                              = default;
    ReadyQueue(const ReadyQueue &)            = delete;
    ReadyQueue &operator= (const ReadyQueue &)= delete;

public:
    /// Append to the tail of its priority queue (round-robin fair).
    void Push(Task &task);

    /// Detach and return the highest-priority head, or nullptr when empty.
    [[nodiscard]] Task *PopHighest();

    [[nodiscard]] bool IsEmpty() const;

    /// Highest ready priority, or S_PRIO_LEVELS when empty.
    uint32_t HighestPriority() const;
};
