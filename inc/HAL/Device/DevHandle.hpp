/**
 * @file DevHandle.hpp
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Type-erased device handle for the device registry (lifecycle + optional char + serial).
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

#include "Concepts/DeviceCep.hh"

namespace dev {

/// Type-erased device port for dev::Manager (lifecycle + optional char + serial).
/// Not a device base class: it only exposes capabilities the wrapped object has.
class Handle {
private:
    using initFn_u     = int (*)(void *);
    using deinitFn_u   = void (*)(void *);
    using nameFn_u     = std::string_view (*)(void *);
    using readCharFn_u = std::optional<uint8_t> (*)(void *);
    using putCharFn_u  = int (*)(void *, uint8_t);
    using setConfigFn_u= int (*)(void *, const drv::uart::Config *);
    using configFn_u   = int (*)(void *, drv::uart::Config *);

    void *pObj_ {};
    initFn_u pInit_ {};
    deinitFn_u pDeinit_ {};
    nameFn_u pName_ {};
    readCharFn_u pReadChar_ {};
    putCharFn_u pPutChar_ {};
    setConfigFn_u pSetConfig_ {};
    configFn_u pConfig_ {};

public:
    Handle()= default;

    template <typename D>
        requires cep::DeviceLifecycle<D>
    explicit Handle(D &impl)
        : pObj_(static_cast<void *>(&impl)),
          pInit_(initThunk<D>),
          pDeinit_(deinitThunk<D>),
          pName_(nameThunk<D>),
          pReadChar_(readCharThunk<D>),
          pPutChar_(putCharThunk<D>),
          pSetConfig_(setConfigThunk<D>),
          pConfig_(configThunk<D>)
    {
    }

public:
    [[nodiscard]] explicit operator bool() const { return pObj_ != nullptr; }

    [[nodiscard]] bool IsCharDevice() const
    {
        return pReadChar_ != nullptr && pPutChar_ != nullptr;
    }

    [[nodiscard]] bool IsSerialDevice() const
    {
        return pSetConfig_ != nullptr && pConfig_ != nullptr;
    }

    int Init() const
    {
        return pInit_ != nullptr ? pInit_(pObj_) : -1;
    }

    void Deinit() const
    {
        if(pDeinit_ != nullptr) {
            pDeinit_(pObj_);
        }
    }

    [[nodiscard]] std::string_view Name() const
    {
        return pName_ != nullptr ? pName_(pObj_) : std::string_view {};
    }

    [[nodiscard]] std::optional<uint8_t> ReadChar() const
    {
        return pReadChar_ != nullptr ? pReadChar_(pObj_) : std::nullopt;
    }

    int PutChar(uint8_t c) const
    {
        return pPutChar_ != nullptr ? pPutChar_(pObj_, c) : -1;
    }

    int SetConfig(const drv::uart::Config &cfg) const
    {
        return pSetConfig_ != nullptr ? pSetConfig_(pObj_, &cfg) : -1;
    }

    int Config(drv::uart::Config &cfg) const
    {
        return pConfig_ != nullptr ? pConfig_(pObj_, &cfg) : -1;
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
