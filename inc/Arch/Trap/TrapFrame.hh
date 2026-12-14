/**
 * @file TrapFrame.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Per-hart scratch + GP save layout for S/U trap entry.
 *
 * sscratch protocol (Linux/xv6 style, S-mode stvec):
 *   - Running in S-mode: sscratch == 0
 *   - Running in U-mode: sscratch == &HartScratch for this hart
 *
 * Entry does `csrrw t6, sscratch, t6`:
 *   - t6 == 0       → trap from kernel; restore t6 and use current sp
 *   - t6 == scratch → trap from U-mode; switch to scratch->kernelSp_
 *
 * @version 0.1
 * @ref
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <cstdint>

namespace arch::trap {

/// Caller-saved GP frame on the kernel stack (matches trap_entry.S offsets).
struct GpFrame {
    uint64_t ra_;        // 0
    uint64_t padSp_;     // 8  (sp itself is not stored here)
    uint64_t gp_;        // 16
    uint64_t tp_;        // 24
    uint64_t t0_;        // 32
    uint64_t t1_;        // 40
    uint64_t t2_;        // 48
    uint64_t padS0_;     // 56
    uint64_t padS1_;     // 64
    uint64_t a0_;        // 72
    uint64_t a1_;        // 80
    uint64_t a2_;        // 88
    uint64_t a3_;        // 96
    uint64_t a4_;        // 104
    uint64_t a5_;        // 112
    uint64_t a6_;        // 120
    uint64_t a7_;        // 128
    uint64_t padS2_[10]; // 136..208
    uint64_t t3_;        // 216
    uint64_t t4_;        // 224
    uint64_t t5_;        // 232
    uint64_t t6_;        // 240
    uint64_t padEnd_;    // 248 → total 256
};

static_assert(sizeof(GpFrame) == 256);

/// Per-hart scratch pointed to by sscratch while in U-mode.
struct HartScratch {
    uint64_t userSp_;   // filled on U→S entry
    uint64_t kernelSp_; // prepared before sret to U
    uint64_t hartId_;
    uint64_t userT6_; // user t6 parked from sscratch after swap
};

} // namespace arch::trap
