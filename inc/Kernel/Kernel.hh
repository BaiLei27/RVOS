/**
 * @file Kernel.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Kernel bring-up singleton: board init, trap wiring and the S-mode main loop.
 *
 * @version 0.1
 * @ref
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once
#include <cstdint>

#include "Device/DevManager.hh"

class Kernel: public ISingleton<Kernel> {
private:
    dev::Manager *PdevMgr_ {};
    bool Ready_ { false };
    uint64_t TickCount_ { 0 };

public:
    using ISingleton<Kernel>::ISingleton;

public:
    int Run();

private:
    int boardInit();
    int init();
    [[noreturn]] static void supervisorMain();
    static void onTimerTick() noexcept; // callback type is void(*)() noexcept
    static void onUartIRQ() noexcept;   // callback type is void(*)() noexcept
};
