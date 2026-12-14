/**
 * @file DevManager.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Central registry and lifecycle for HAL devices (type-erased handles + legacy IDevice*).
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

#include "Device/Console.hpp"
#include "Device/IDevice.hh"
#include "Util/ISingleton.hpp"

namespace dev {

class Manager: public ISingleton<Manager> {
private:
    static constexpr size_t G_MAX_DEVICES { 32 }; // Registry capacity; sizes Entries_ below.

    struct Entry {
        dev::Handle devHandle_;
        IDevice *pLegacy_ {};
    };

    std::array<Entry, G_MAX_DEVICES> Entries_ {};
    dev::Console Console_ {};
    size_t Count_ {};

public:
    // explicit Manager(Access a): ISingleton<Manager>(a) { } // This is the only valid singleton entry for construction.
    using ISingleton<Manager>::ISingleton;

public:
    int Register(const dev::Handle &handle);
    int Register(IDevice *pDev);

    int InitAll();
    void DeinitAll();

    [[nodiscard]] dev::Handle FindHandle(std::string_view name) const;
    IDevice *Find(std::string_view name) const;

    /// Register a console backed by the named char device (the UART).
    int SetConsole(std::string_view name);

    /// The system console; unbound when SetConsole was not called.
    template <typename Self>
    auto &&Console(this Self &&self)
    {
        return self.Console_;
    }

    [[nodiscard]] size_t Count() const;
};

} // namespace dev
