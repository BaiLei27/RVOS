/**
 * @file CircBuffer.hpp
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Fixed-capacity ring buffer for bare-metal producer/consumer paths.
 *
 * Storage lives inline in the object: no dynamic allocation, no indirection.
 * The buffer is single-threaded by design; callers that share it between an
 * ISR and the main path must serialize externally.
 *
 * @note Type Contract (Lifecycle):
 * Because storage is an inline std::array, elements are constructed upon
 * buffer creation and destroyed upon buffer destruction. PopBack() and Clear()
 * logically remove elements but DO NOT invoke their destructors.
 * For bare-metal use, it is highly recommended to use Trivial/POD types
 * (e.g., structs, primitives). If used with non-trivial types (e.g., std::string),
 * be aware that logically popped elements still hold resources until overwritten.
 *
 * @version 0.2
 * @date 26-12-17-00:00 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <utility>

namespace util {

/// Ring buffer holding up to N elements of T; a full buffer never overwrites.
template <typename T, size_t N>
class CircBuffer {
private:
    static_assert(N > 0, "CircBuffer needs a non-zero capacity");

    std::array<T, N> Buf_ {};
    size_t Head_ {};
    size_t Size_ {};

public:
    [[nodiscard]] bool IsEmpty() const { return 0 == Size_; }

    [[nodiscard]] bool IsFull() const { return Size_ == N; }

    size_t Size() const { return Size_; }

    size_t Space() const { return N - Size_; }

    /// Append one element by copy; returns false when the buffer is full.
    bool Push(const T &value)
    {
        if(IsFull()) {
            return false;
        }
        Buf_[(Head_ + Size_) % N]= value;
        ++Size_;
        return true;
    }

    /// Append one element by move; returns false when the buffer is full. enables support for move-only types (e.g., std::unique_ptr).
    bool Push(T &&value)
    {
        if(IsFull()) {
            return false;
        }
        Buf_[(Head_ + Size_) % N]= std::move(value);
        ++Size_;
        return true;
    }

    /**
     * @brief Remove and return the oldest element by move; nullopt when empty.
     * The vacated slot is left in a valid but unspecified state,
     * and will be safely overwritten by the next Push().
     * @return std::optional<T>
     */
    [[nodiscard]] std::optional<T> Pop()
    {
        if(IsEmpty()) {
            return std::nullopt;
        }
        std::optional<T> res { std::move(Buf_[Head_]) };
        Head_= (Head_ + 1) % N;
        --Size_;
        return res;
    }

    /// Drop the newest element (backspace-style undo); false when empty. @warning Does NOT invoke the destructor of the dropped element.
    bool PopBack()
    {
        if(IsEmpty()) {
            return false;
        }
        --Size_;
        return true;
    }

    /// Logically clear the buffer @warning Does NOT invoke destructors of the contained elements.
    void Clear()
    {
        Head_= 0;
        Size_= 0;
    }

    /// Peek at the oldest element without removing it; nullptr when empty.
    [[nodiscard]] const T *Front() const
    {
        return IsEmpty() ? nullptr : &Buf_[Head_];
    }
};

} // namespace util
