/**
 * @file MMIO.hpp
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Type-safe memory-mapped register access with zero runtime overhead.
 *
 * 1. Template class over plain class/function: each instance's bit-width is fixed at compile time (uint8_t/uint16_t/uint32_t),
 *    giving type-safe access with full inlining and zero runtime overhead.
 * 2. Wraps volatile T*: guarantees every access is treated as a hardware operation, so the compiler cannot optimize it away.
 * 3. Member functions: Read()/Write() for clear register I/O; SetBits()/ClearBits() for atomic read-modify-write without manual masking mistakes.
 * 4. Object semantics: one MMIO object = one physical register, making drivers self-documenting (e.g. lcr.Write(0x03) is far clearer than a raw address macro).
 *
 * @version 0.1
 * @ref
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <cstdint>
#include <type_traits>

template <typename T>
class PMMIO {
private:
    volatile T *Addr_ {};

public:
    explicit PMMIO(uintptr_t addr): Addr_(reinterpret_cast<volatile T *>(addr)) { }

    PMMIO &operator= (T val)
    {
        Write(val);
        return *this;
    }

    explicit operator T() const { return Read(); }

public:
    T Read() const { return *Addr_; }

    void Write(T val) { *Addr_= val; }

    void SetBits(T mask) { *Addr_|= mask; }

    void ClearBits(T mask) { *Addr_&= ~mask; }

    void Set(uint8_t pos= 0) { *Addr_|= 1 << pos; }

    void Reset(uint8_t pos= 0) { *Addr_&= ~(1 << pos); }

    void ToggleBits(T mask) { *Addr_^= mask; }

    template <typename Self>
    auto *Addr(this Self &&s) { return s.Addr_; }
};

template <typename T>
class MMIO {
private:
    volatile T Val_ {};

public:
    MMIO()                        = delete;
    ~MMIO()                       = delete;
    MMIO(const MMIO &)            = delete;
    MMIO &operator= (const MMIO &)= delete;

    MMIO &operator= (T val)
    {
        Write(val);
        return *this;
    }

    explicit operator T() const { return Read(); }

public:
    [[nodiscard]] T Read() const { return Val_; }

    void Write(T val) { Val_= val; }

    void SetBits(T mask) { Val_|= mask; }

    void ClearBits(T mask) { Val_&= ~mask; }

    void Set(uint8_t pos= 0) { Val_|= 1 << pos; }

    void Reset(uint8_t pos= 0) { Val_&= ~(1 << pos); }

    void ToggleBits(T mask) { Val_^= mask; }

    template <typename Self>
    auto *Addr(this Self &&s) { return &s.Val_; }
};

namespace mmio {

template <typename T>
    requires std::is_unsigned_v<T>
[[nodiscard]] inline T Read(uintptr_t addr)
{
    return PMMIO<T>(addr).Read();
}

inline void Write(uintptr_t addr, auto val)
    requires std::is_unsigned_v<decltype(val)>
{
    PMMIO<decltype(val)>(addr).Write(val);
}

inline void SetBits(uintptr_t addr, auto mask)
    requires std::is_unsigned_v<decltype(mask)>
{
    PMMIO<decltype(mask)>(addr).SetBits(mask);
}

inline void ClearBits(uintptr_t addr, auto mask)
    requires std::is_unsigned_v<decltype(mask)>
{
    PMMIO<decltype(mask)>(addr).ClearBits(mask);
}

} // namespace mmio
