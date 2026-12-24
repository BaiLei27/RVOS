/**
 * @file DevCRTP.hpp
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Char CRTP helper and UART Serial base (IRQ poly only).
 *
 * PutChar / ReadChar / Init / config live on the concrete driver (concepts).
 * Serial& is only for board/kernel IRQ wiring without naming the UART IP.
 *
 * @version 0.1
 * @ref
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <cstdint>
#include <string_view>
#include <utility>

namespace dev {

/// Character-device CRTP base: any driver that implements PutChar gets Puts.
class Char {
public:
    template <typename Self>
    int Puts(this Self &&self, std::string_view text)
    {
        for(const auto &c: text) {
            if(std::forward<Self>(self).PutChar(static_cast<uint8_t>(c)) < 0) {
                return -1;
            }
        }
        return 0;
    }

protected:
    Char() = default;
    ~Char()= default;
};

/// UART-class base: IRQ surface for Serial&. Char I/O is on the concrete driver.
class Serial: public Char {
protected:
    uint16_t IRQ_ {};

public:
    virtual ~Serial()= default;

public:
    [[nodiscard]] virtual uint16_t IRQ() const { return IRQ_; }

    virtual void EnableRxIRQ() { }

    virtual void EnableTxIRQ() { }

    virtual void DisableIRQ() { }

    virtual void HandleIRQ() { }

protected:
    Serial()= default;

    explicit Serial(uint16_t irq): IRQ_(irq) { }
};

} // namespace dev
