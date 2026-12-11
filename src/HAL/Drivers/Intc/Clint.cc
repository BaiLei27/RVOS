#include "Drivers/Intc/Clint.hh"

#include "MMIO/MMIO.hpp"

namespace drv::intc {

Clint::Clint(const dts::Node &node) noexcept
    : Base_(node.base_)
{
}

int Clint::Init() noexcept
{
    if(HasInit_) {
        return 0;
    }
    if(0U == Base_) {
        return -1;
    }
    HasInit_= true;
    return 0;
}

void Clint::Deinit() noexcept
{
    HasInit_= false;
}

std::string_view Clint::Name() const noexcept
{
    return "clint0";
}

uintptr_t Clint::msipAddr(uint64_t hart) const noexcept
{
    return Base_ + S_MSIP_BASE + S_MSIP_STRIDE * hart;
}

uintptr_t Clint::mtimecmpAddr(uint64_t hart) const noexcept
{
    return Base_ + S_MTIMECMP_BASE + S_MTIMECMP_STRIDE * hart;
}

uintptr_t Clint::mtimeAddr() const noexcept
{
    return Base_ + S_MTIME_OFF;
}

uint64_t Clint::ReadMtime() const noexcept
{
    return mmio::Read64(mtimeAddr());
}

void Clint::WriteMtimecmp(uint64_t hart, uint64_t value) noexcept
{
    mmio::Write64(mtimecmpAddr(hart), value);
}

void Clint::SetMsip(uint64_t hart, bool pending) noexcept
{
    mmio::Write32(msipAddr(hart), pending ? 1U : 0U);
}

} // namespace drv::intc
