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

#include "Util/ISingleton.hpp"

class Kernel: public ISingleton<Kernel> {
public:
    using ISingleton<Kernel>::ISingleton;

private:
    uint64_t TickCount_ {};
    bool IsReady_ {};

public:
    int Run();

private:
    int boardInit();
    int init();
    [[noreturn]] static void supervisorMain();
    static void onTimerTick() noexcept; // callback type is void(*)() noexcept
    static void onUartIRQ() noexcept;   // callback type is void(*)() noexcept

    // Demo kernel threads proving the scheduler (replaced by real work later).
    static void demoTaskA();
    static void demoTaskB();
};
