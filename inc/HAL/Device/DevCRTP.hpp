/**
 * @file DevCRTP.hpp
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Deducing-this CRTP bases for character and serial device drivers.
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

#include "Drivers/Serial/UartConfig.hh"

/// Character-device CRTP base: any driver that implements PutChar gets Puts.
class Char {
protected:
    Char() = default;
    ~Char()= default;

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
};

/// Deducing-this base for UART-class drivers; Derived implements SetConfig / Config.
class Serial: public Char {
protected:
    Serial()= default;

    explicit Serial(uint16_t irq): IRQ_(irq) { }

    ~Serial()= default;

    uint16_t IRQ_ {};

public:
    template <typename Self>
    int SetConfig(this Self &&self, const drv::uart::Config &cfg)
    {
        return std::forward<Self>(self).SetConfig(cfg);
    }

    template <typename Self>
    int Config(this Self &&self, drv::uart::Config &cfg)
    {
        return std::forward<Self>(self).Config(cfg);
    }

    [[nodiscard]] virtual uint16_t IRQ() const { return IRQ_; }

    /// Board/kernel talk to Serial&, not a concrete UART IP.
    virtual void EnableRxIRQ() { }

    virtual void EnableTxIRQ() { }

    virtual void DisableIRQ() { }

    virtual void HandleIRQ() { }
};
