#include "Drivers/Intc/Clint.hh"
#include "MMIO/MMIO.hpp"

namespace drv {

Clint::Clint(const dts::Node &node)
    : Base_(node.base_)
{
}

int Clint::Init()
{
    if(HasInit_) {
        return 0;
    }
    if(0 == Base_) {
        return -1;
    }
    HasInit_= true;
    return 0;
}

void Clint::Deinit()
{
    HasInit_= false;
}

std::string_view Clint::Name()
{
    return "clint0";
}

uintptr_t Clint::msipAddr(uint32_t hart) const
{
    return Base_ + S_MSIP_BASE + S_MSIP_STRIDE * hart;
}

uintptr_t Clint::mtimecmpAddr(uint32_t hart) const
{
    return Base_ + S_MTIMECMP_BASE + S_MTIMECMP_STRIDE * hart;
}

uintptr_t Clint::mtimeAddr() const
{
    return Base_ + S_MTIME_OFF;
}

uint64_t Clint::ReadMtime() const
{
    return mmio::Read<uint64_t>(mtimeAddr());
}

void Clint::WriteMtimecmp(uint32_t hart, uint64_t value)
{
    mmio::Write(mtimecmpAddr(hart), value);
}

void Clint::SetMsip(uint32_t hart, bool isPending)
{
    mmio::Write(msipAddr(hart), isPending ? 1U : 0U);
}

} // namespace drv
