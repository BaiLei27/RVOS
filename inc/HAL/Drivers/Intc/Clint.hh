/**
 * @file Clint.hh
 * @brief SiFive CLINT device (mtime / mtimecmp / msip)
 *
 * Named register map + mmio::Read64/Write32 (sys_read32 / readl).
 * Timer path today uses Sstc; CLINT remains for mtime/IPI later.
 */
#pragma once

#include <cstdint>
#include <string_view>

#include "Platform/DeviceTrees.hh"

namespace drv::intc {

class Clint {
public:
    explicit Clint(const dts::Node &node) noexcept;

    int Init() noexcept;
    void Deinit() noexcept;
    [[nodiscard]] std::string_view Name() const noexcept;

    [[nodiscard]] uint64_t ReadMtime() const noexcept;
    void WriteMtimecmp(uint64_t hart, uint64_t value) noexcept;
    void SetMsip(uint64_t hart, bool pending) noexcept;

private:
    static constexpr uint32_t S_MSIP_BASE       = 0x0000U;
    static constexpr uint32_t S_MTIMECMP_BASE   = 0x4000U;
    static constexpr uint32_t S_MTIME_OFF       = 0xBFF8U;
    static constexpr uint32_t S_MSIP_STRIDE     = 4U;
    static constexpr uint32_t S_MTIMECMP_STRIDE = 8U;

    [[nodiscard]] uintptr_t msipAddr(uint64_t hart) const noexcept;
    [[nodiscard]] uintptr_t mtimecmpAddr(uint64_t hart) const noexcept;
    [[nodiscard]] uintptr_t mtimeAddr() const noexcept;

    uintptr_t Base_ {};
    bool HasInit_ {};
};

} // namespace drv::intc
