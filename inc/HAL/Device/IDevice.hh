/**
 * @file IDevice.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Legacy polymorphic device port (prefer dev::Handle + DeviceLifecycle concept).
 *
 * @version 0.1
 * @ref
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <string_view>

/// @brief Legacy polymorphic device port. Prefer dev::Handle + DeviceLifecycle concept.
class IDevice {
protected:
    std::string_view Name_;

public:
    explicit IDevice(std::string_view name= "null"): Name_(name) { }

    virtual ~IDevice()= default;

public:
    // virtual int PowerUp()= 0;
    virtual int Init()   = 0;
    virtual void Deinit()= 0;

    virtual int Suspend() { return 0; }

    virtual int Resume() { return 0; }

    virtual std::string_view Name() const= 0;

    virtual int Control(int cmd, void *pArg) { return -1; }
};
