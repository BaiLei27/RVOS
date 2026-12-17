/**
 * @file Console.hpp
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief System console as a character device (xv6 console.c / Linux tty).
 *
 * Layering:
 *   Console : Char        - the device node the kernel reads/writes (top)
 *   LineDiscipline        - input editing: backspace, kill line (middle)
 *   backing CharDevice    - type-erased Handle (UART / virtio-console / …)
 *
 * IRQ path: UART → Console::Intr (echo + edit). Output path: Print / PutChar.
 *
 * @version 0.1
 * @ref
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <array>
#include <cstddef>
#include <type_traits>

#include "ISingleton.hpp"
#include "Device/DevCRTP.hpp"
#include "Device/DevHandle.hpp"

namespace dev {

/// Format wrappers pick the numeric base at the call site, no runtime parsing.
struct Hex {
    uint64_t value_;
};

struct Dec {
    uint64_t value_;
};

[[nodiscard]] constexpr Hex HEX(uint64_t value) { return Hex { value }; }

[[nodiscard]] constexpr Dec DEC(uint64_t value) { return Dec { value }; }

/// What the line discipline wants echoed back to the terminal.
enum class LdiscAction : uint8_t {
    NONE,
    ECHO,
    BACKSPACE,
    KILL_LINE,
};

/// Input line editing between the UART and the console reader.
/// xv6 consoleintr / Linux n_tty: backspace erases, Ctrl+U kills the line.
class LineDiscipline {
private:
    static constexpr size_t S_CAP= 128U;

    std::array<uint8_t, S_CAP> Buf_ {};
    size_t Head_ {};
    size_t Count_ {};
    size_t Erased_ {}; // chars removed by the last BACKSPACE / KILL_LINE

public:
    LdiscAction Input(uint8_t c);
    [[nodiscard]] std::optional<uint8_t> Read();
    [[nodiscard]] bool Empty() const;
    [[nodiscard]] size_t Erased() const;
};

/// The system console singleton over a bound CharDevice.
class Console: public Char, public ISingleton<Console> {
private:
    Handle Backing_; // Type-erased char backend; board owns the driver object.
    LineDiscipline Ldisc_ {};
    std::string_view Prompt_;

public:
    using ISingleton<Console>::ISingleton;

    /// Bind any lifecycle + char device (concrete type; usually from board TU).
    template <typename D>
        requires cep::DeviceLifecycle<D> && cep::CharDevice<D>
    void Bind(D &backing)
    {
        Backing_= Handle { backing };
    }

    [[nodiscard]] bool HasBound() const;

    /// Show this prompt now and again after each completed input line.
    void SetPrompt(std::string_view prompt);

    /// UART RX interrupt path: CR→LF, edit, echo.
    void Intr(uint8_t raw);

    int PutChar(uint8_t c) const;
    [[nodiscard]] std::optional<uint8_t> ReadChar();

    /// Variadic print: formats every argument in order and writes through PutChar.
    template <typename... Args>
    void Print(Args &&...args) const
    {
        (put(args), ...);
    }

private:
    void echoAction(LdiscAction action, uint8_t c);

    void put(std::string_view text) const;
    void put(const char *pText) const;
    void put(char ch) const;
    void put(Hex value) const;
    void put(Dec value) const;

    /// Plain integers print as decimal; use HEX() / DEC() to pick the base explicitly.
    template <typename T>
        requires std::is_integral_v<T>
    void put(T value) const
    {
        if constexpr(std::is_signed_v<T>) {
            if(value < 0) {
                put('-');
                putDec(0U - static_cast<uint64_t>(value));
                return;
            }
        }
        putDec(static_cast<uint64_t>(value));
    }

    void putHex(uint64_t value) const;
    void putDec(uint64_t value) const;
};

} // namespace dev
