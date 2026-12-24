/**
 * @file SchedContext.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Callee-saved register set preserved across a context switch.
 *
 * Integer-only on purpose (xv6 style): kernel threads must not keep live
 * floating-point values across a switch. Add fs0-fs11 to SchedContext and
 * switch.S when FP context (sstatus.FS) is introduced.
 *
 * @version 0.1
 * @ref xv6 swtch.S, Zephyr arch_switch (z_riscv)
 * @date 26-12-23
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <cstdint>

namespace sched {

/// Callee-saved registers a cooperative switch must carry per task (RISC-V LP64).Offsets match arch_ctx_switch in switch.S.
struct Context {
    uint64_t ra_;  // 0   resume address
    uint64_t sp_;  // 8   resume stack pointer
    uint64_t s0_;  // 16
    uint64_t s1_;  // 24
    uint64_t s2_;  // 32
    uint64_t s3_;  // 40
    uint64_t s4_;  // 48
    uint64_t s5_;  // 56
    uint64_t s6_;  // 64
    uint64_t s7_;  // 72
    uint64_t s8_;  // 80
    uint64_t s9_;  // 88
    uint64_t s10_; // 96
    uint64_t s11_; // 104
};

static_assert(sizeof(Context) == 112);

} // namespace sched

extern "C" {
    /// Save the running context into pFrom, restore pTo, and return into pTo.
    void arch_ctx_switch(sched::Context *pFrom, const sched::Context *pTo);
}
