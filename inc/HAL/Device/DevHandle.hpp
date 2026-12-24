/**
 * @file DevHandle.hpp
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Type-erased device port (lifecycle + optional char + serial).
 *
 * Used by Console for a CharDevice backend without naming the concrete IP.
 *
 * @version 0.1
 * @ref
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

#include "Drivers/Serial/UartConfig.hh"
#include "Util/Concepts/DevCep.hh"

namespace dev {

/// Type-erased device port (lifecycle + optional char + serial).
/// Not a device base class: it only exposes capabilities the wrapped object has.
class Handler {
private:
    using initFn_u     = int (*)(void *);
    using deinitFn_u   = void (*)(void *);
    using nameFn_u     = std::string_view (*)(void *);
    using readCharFn_u = std::optional<uint8_t> (*)(void *);
    using putCharFn_u  = int (*)(void *, uint8_t);
    using setConfigFn_u= int (*)(void *, const drv::uart::Config *);
    using configFn_u   = int (*)(void *, drv::uart::Config *);

    void *PObj_ {};
    initFn_u PInit_ {};
    deinitFn_u PDeinit_ {};
    nameFn_u PName_ {};
    readCharFn_u PReadChar_ {};
    putCharFn_u PPutChar_ {};
    setConfigFn_u PSetConfig_ {};
    configFn_u PConfig_ {};

public:
    Handler()= default;

    template <typename D>
        requires cep::DeviceLifecycle<D>
    explicit Handler(D &impl)
        : PObj_(static_cast<void *>(&impl)),
          PInit_(initThunk<D>),
          PDeinit_(deinitThunk<D>),
          PName_(nameThunk<D>),
          PReadChar_(readCharThunk<D>),
          PPutChar_(putCharThunk<D>),
          PSetConfig_(setConfigThunk<D>),
          PConfig_(configThunk<D>)
    {
    }

    [[nodiscard]] explicit operator bool() const { return PObj_ != nullptr; }

public:
    [[nodiscard]] bool IsCharDevice() const
    {
        return PReadChar_ != nullptr && PPutChar_ != nullptr;
    }

    [[nodiscard]] bool IsSerialDevice() const
    {
        return PSetConfig_ != nullptr && PConfig_ != nullptr;
    }

    int Init() const
    {
        return PInit_ != nullptr ? PInit_(PObj_) : -1;
    }

    void Deinit() const
    {
        if(PDeinit_ != nullptr) {
            PDeinit_(PObj_);
        }
    }

    [[nodiscard]] std::string_view Name() const
    {
        return PName_ != nullptr ? PName_(PObj_) : std::string_view {};
    }

    [[nodiscard]] std::optional<uint8_t> ReadChar() const
    {
        return PReadChar_ != nullptr ? PReadChar_(PObj_) : std::nullopt;
    }

    int PutChar(uint8_t c) const
    {
        return PPutChar_ != nullptr ? PPutChar_(PObj_, c) : -1;
    }

    int SetConfig(const drv::uart::Config &cfg) const
    {
        return PSetConfig_ != nullptr ? PSetConfig_(PObj_, &cfg) : -1;
    }

    int Config(drv::uart::Config &cfg) const
    {
        return PConfig_ != nullptr ? PConfig_(PObj_, &cfg) : -1;
    }

private:
    template <typename D>
    static int initThunk(void *pFunc)
    {
        return static_cast<D *>(pFunc)->Init();
    }

    template <typename D>
    static void deinitThunk(void *pObj)
    {
        static_cast<D *>(pObj)->Deinit();
    }

    template <typename D>
    static std::string_view nameThunk(void *pObj)
    {
        return static_cast<D *>(pObj)->Name();
    }

    template <typename D>
    static std::optional<uint8_t> readCharThunk(void *pObj)
    {
        if constexpr(cep::CharReadable<D>) {
            return static_cast<D *>(pObj)->ReadChar();
        } else {
            return std::nullopt;
        }
    }

    template <typename D>
    static int putCharThunk(void *pObj, uint8_t c)
    {
        if constexpr(cep::CharWritable<D>) {
            return static_cast<D *>(pObj)->PutChar(c);
        } else {
            return -1;
        }
    }

    template <typename D>
    static int setConfigThunk(void *pObj, const drv::uart::Config *pCfg)
    {
        if constexpr(cep::SerialConfigurable<D>) {
            return static_cast<D *>(pObj)->SetConfig(*pCfg);
        } else {
            return -1;
        }
    }

    template <typename D>
    static int configThunk(void *pObj, drv::uart::Config *pCfg)
    {
        if constexpr(cep::SerialConfigurable<D>) {
            return static_cast<D *>(pObj)->Config(*pCfg);
        } else {
            return -1;
        }
    }
};

} // namespace dev
