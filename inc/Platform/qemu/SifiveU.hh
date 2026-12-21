/**
 * @file SifiveU.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief QEMU sifive_u board node table (compile-time selected via -DRVOS_BOARD).
 *
 * Mirrors tmp/sfu.dts (SiFive HiFive Unleashed A00): sifive,uart0 UARTs, PLIC,
 * CLINT; no APLIC and no virtio. The SiFive UART is 16550-compatible enough for
 * the NS16550A driver.
 *
 * @version 0.1
 * @ref
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include "Platform/DevTrees.hh"

/**
see https://github.com/qemu/qemu/blob/master/hw/riscv/sifive_u.c, sifive_u_memmap[]
// CLINT timebase frequency
#define CLINT_TIMEBASE_FREQ 1000000
static const MemMapEntry sifive_u_memmap[] = {
    [SIFIVE_U_DEV_DEBUG] =    {        0x0,      0x100 },
    [SIFIVE_U_DEV_MROM] =     {     0x1000,     0xf000 },
    [SIFIVE_U_DEV_CLINT] =    {  0x2000000,    0x10000 },
    [SIFIVE_U_DEV_L2CC] =     {  0x2010000,     0x1000 },
    [SIFIVE_U_DEV_PDMA] =     {  0x3000000,   0x100000 },
    [SIFIVE_U_DEV_L2LIM] =    {  0x8000000,  0x2000000 },
    [SIFIVE_U_DEV_PLIC] =     {  0xc000000,  0x4000000 },
    [SIFIVE_U_DEV_PRCI] =     { 0x10000000,     0x1000 },
    [SIFIVE_U_DEV_UART0] =    { 0x10010000,     0x1000 },
    [SIFIVE_U_DEV_UART1] =    { 0x10011000,     0x1000 },
    [SIFIVE_U_DEV_PWM0] =     { 0x10020000,     0x1000 },
    [SIFIVE_U_DEV_PWM1] =     { 0x10021000,     0x1000 },
    [SIFIVE_U_DEV_QSPI0] =    { 0x10040000,     0x1000 },
    [SIFIVE_U_DEV_QSPI2] =    { 0x10050000,     0x1000 },
    [SIFIVE_U_DEV_GPIO] =     { 0x10060000,     0x1000 },
    [SIFIVE_U_DEV_OTP] =      { 0x10070000,     0x1000 },
    [SIFIVE_U_DEV_GEM] =      { 0x10090000,     0x2000 },
    [SIFIVE_U_DEV_GEM_MGMT] = { 0x100a0000,     0x1000 },
    [SIFIVE_U_DEV_DMC] =      { 0x100b0000,    0x10000 },
    [SIFIVE_U_DEV_FLASH0] =   { 0x20000000, 0x10000000 },
    [SIFIVE_U_DEV_DRAM] =     { 0x80000000,        0x0 },
};
 */
namespace dts::sifive::u {

enum class NodeId : uint8_t {
    UART0= 0,
    UART1,
    CLINT,
    PLIC,
};

/// sifive_u map; timebase-frequency = 1 MHz (cpu@N in sfu.dts).
inline constexpr NodeTable<NodeId, 4> G_NODES({
    Node { .name_= "uart0", .compatible_= "sifive,uart0",      .base_= 0x10010000UL, .size_= 0x1000U,    .clockHz_= 1000000U, .irq_= 4U },
    Node { .name_= "uart1", .compatible_= "sifive,uart0",      .base_= 0x10011000UL, .size_= 0x1000U,    .clockHz_= 1000000U, .irq_= 5U },
    Node { .name_= "clint", .compatible_= "sifive,clint0",     .base_= 0x02000000UL, .size_= 0x10000U,   .clockHz_= 0U,       .irq_= 0U },
    Node { .name_= "plic",  .compatible_= "sifive,plic-1.0.0", .base_= 0x0c000000UL, .size_= 0x4000000U, .clockHz_= 0U,       .irq_= 0U },
});

static_assert(std::to_underlying(NodeId::PLIC) + 1U == G_NODES.COUNT, "NodeId must cover every node"); // NOLINT

} // namespace dts::sifive::u
