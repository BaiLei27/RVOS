/**
 * @file Virt.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief QEMU virt board node table (compile-time selected via -DRVOS_BOARD).
 *
 * The generic dts::Node model lives in Platform/DevTrees.hh and the board
 * contract in Platform/Board.hh; this header is the QEMU-virt-specific node
 * table. Upper layers use dts::board::* and never include this file.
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
 * see https://github.com/qemu/qemu/blob/master/hw/riscv/virt.c, virt_memmap[]
    static const MemMapEntry virt_memmap[]= {
        [VIRT_DEBUG]       = { 0x0,        0x100                             },
        [VIRT_MROM]        = { 0x1000,     0xf000                            },
        [VIRT_TEST]        = { 0x100000,   0x1000                            },
        [VIRT_RTC]         = { 0x101000,   0x1000                            },
        [VIRT_CLINT]       = { 0x2000000,  0x10000                           },
        [VIRT_ACLINT_SSWI] = { 0x2F00000,  0x4000                            },
        [VIRT_PCIE_PIO]    = { 0x3000000,  0x10000                           },
        [VIRT_IOMMU_SYS]   = { 0x3010000,  0x1000                            },
        [VIRT_PLATFORM_BUS]= { 0x4000000,  0x2000000                         },
        [VIRT_PLIC]        = { 0xc000000,  VIRT_PLIC_SIZE(VIRT_CPUS_MAX * 2) },
        [VIRT_APLIC_M]     = { 0xc000000,  APLIC_SIZE(VIRT_CPUS_MAX)         },
        [VIRT_APLIC_S]     = { 0xd000000,  APLIC_SIZE(VIRT_CPUS_MAX)         },
        [VIRT_UART0]       = { 0x10000000, 0x100                             },
        [VIRT_VIRTIO]      = { 0x10001000, 0x1000                            },
        [VIRT_FW_CFG]      = { 0x10100000, 0x18                              },
        [VIRT_FLASH]       = { 0x20000000, 0x4000000                         },
        [VIRT_IMSIC_M]     = { 0x24000000, VIRT_IMSIC_MAX_SIZE               },
        [VIRT_IMSIC_S]     = { 0x28000000, VIRT_IMSIC_MAX_SIZE               },
        [VIRT_PCIE_ECAM]   = { 0x30000000, 0x10000000                        },
        [VIRT_PCIE_MMIO]   = { 0x40000000, 0x40000000                        },
        [VIRT_DRAM]        = { 0x80000000, 0x0                               },
    };

 * 0x00001000 -- boot ROM, provided by qemu
 * 0x02000000 -- CLINT
 * 0x0C000000 -- PLIC
 * 0x10000000 -- UART0
 * 0x10001000 -- virtio disk
 * 0x80000000 -- boot ROM jumps here in machine mode, where we load our kernel
 */

namespace dts::qemu::virt {

enum class NodeId : uint8_t {
    UART0= 0,
    VIRTIO,
    CLINT,
    PLIC,
    APLIC_S,
};

/// QEMU virt map; APLIC_S is only present when started with `-machine virt,aia=aplic`.
inline constexpr NodeTable<NodeId, 5> G_NODES({
    Node { .name_= "uart0",   .compatible_= "ns16550a",          .base_= 0x10000000UL, .size_= 0x100U,    .clockHz_= 1843200U, .irq_= 10U },
    Node { .name_= "virtio",  .compatible_= "virtio,mmio",       .base_= 0x10001000UL, .size_= 0x1000U,   .clockHz_= 0U,       .irq_= 1U  },
    Node { .name_= "clint",   .compatible_= "sifive,clint0",     .base_= 0x02000000UL, .size_= 0x10000U,  .clockHz_= 0U,       .irq_= 0U  },
    Node { .name_= "plic",    .compatible_= "sifive,plic-1.0.0", .base_= 0x0c000000UL, .size_= 0x400000U, .clockHz_= 0U,       .irq_= 0U  },
    Node { .name_= "aplic_s", .compatible_= "riscv,aplic",       .base_= 0x0d000000UL, .size_= 0x8000U,   .clockHz_= 0U,       .irq_= 0U  },
});

static_assert(std::to_underlying(NodeId::APLIC_S) + 1U == G_NODES.COUNT, "NodeId must cover every node"); // NOLINT

} // namespace dts::qemu::virt
