/**
 * @file Console.hpp
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief System console as a character device (xv6 console.c / Linux tty).
 *
 * Layering:
 *   Console : Char        - the device node the kernel reads/writes (top)
 *   LineDiscipline        - input editing: backspace, kill line (middle)
 *   backing Char (UART)   - real hardware driver (bottom)
 *
 * Console is a character device, not a UART: it derives Char (not Serial) so a
 * virtio-console or memory console can back it just as well as an NS16550A.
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
#include <cstdint>
#include <optional>
#include <string_view>
#include <type_traits>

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
    static constexpr std::size_t S_CAP= 128U;

    std::array<uint8_t, S_CAP> Buf_ {};
    std::size_t Head_ {};
    std::size_t Count_ {};

public:
    /// Edit the buffer with one raw byte; report what to echo.
    LdiscAction Input(uint8_t c);
    /// Pop one edited byte for the reader.
    [[nodiscard]] std::optional<uint8_t> Read();

    [[nodiscard]] bool Empty() const { return 0U == Count_; }
};

/// The system console: a character device layered over a backing UART.
class Console: public Char {
private:
    dev::Handle Backing_;
    LineDiscipline Ldisc_ {};

public:
    /// Bind the backing char device (the UART) this console talks to.
    void Bind(const dev::Handle &backing) { Backing_= backing; }

    [[nodiscard]] bool Bound() const { return static_cast<bool>(Backing_); }

    /// Output: expand LF to CRLF and forward to the backing device.
    int PutChar(uint8_t c) const;
    /// Input: pull raw bytes, run the line discipline, return edited bytes.
    std::optional<uint8_t> ReadChar();

    /// Variadic print: formats every argument in order and writes through PutChar.
    template <typename... Args>
    void Print(Args &&...args) const
    {
        (put(args), ...);
    }

private:
    void put(std::string_view text) const { Puts(text); }

    void put(const char *pText) const
    {
        if(nullptr != pText) {
            Puts(std::string_view { pText });
        }
    }

    void put(char ch) const { (void)PutChar(static_cast<uint8_t>(ch)); }

    void put(Hex value) const { putHex(value.value_); }

    void put(Dec value) const { putDec(value.value_); }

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
