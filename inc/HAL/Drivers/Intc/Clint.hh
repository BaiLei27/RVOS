/**
 * @file Clint.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief SiFive CLINT device (mtime / mtimecmp / msip).
 *
 * Named register map + mmio::Read64/Write (sys_read32 / readl).
 * Timer path today uses Sstc; CLINT remains for mtime/IPI later.
 *
 * @version 0.1
 * @ref
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include "Platform/DevTrees.hh"

namespace drv {

class Clint {
private:
    static constexpr uint32_t S_MSIP_BASE      = 0x0000U;
    static constexpr uint32_t S_MTIMECMP_BASE  = 0x4000U;
    static constexpr uint32_t S_MTIME_OFF      = 0xBFF8U;
    static constexpr uint32_t S_MSIP_STRIDE    = 4U;
    static constexpr uint32_t S_MTIMECMP_STRIDE= 8U;

    uintptr_t Base_ {};
    bool HasInit_ {};

public:
    explicit Clint(const dts::Node &node);

public:
    int Init();
    void Deinit();
    [[nodiscard]] static std::string_view Name();

    [[nodiscard]] uint64_t ReadMtime() const;
    void WriteMtimecmp(uint32_t hart, uint64_t value);
    void SetMsip(uint32_t hart, bool pending);

private:
    [[nodiscard]] uintptr_t msipAddr(uint32_t hart) const;
    [[nodiscard]] uintptr_t mtimecmpAddr(uint32_t hart) const;
    [[nodiscard]] uintptr_t mtimeAddr() const;
};

} // namespace drv
