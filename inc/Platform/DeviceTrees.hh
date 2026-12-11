/**
 * @file DeviceTrees.hh
 * @brief Minimal C++ device tree for the QEMU virt board (constexpr node table)
 */
#pragma once

#include <array>
#include <cstdint>
#include <string_view>
#include <utility>

namespace dts {

struct Node {
    std::string_view name_;
    std::string_view compatible_;
    uintptr_t base_;
    uint32_t size_;
    uint16_t irq_;
    uint32_t clockHz_;
};

namespace qemu {

enum class NodeId : uint8_t {
    UART0= 0,
    VIRTIO,
    CLINT,
    PLIC,
    APLIC_S,
};

/// QEMU virt map; APLIC_S is only present when started with `-machine virt,aia=aplic`.
inline constexpr std::array<Node, 5> G_NODES {
    Node { .name_= "uart0",   .compatible_= "ns16550a",            .base_= 0x10000000UL, .size_= 0x100U,    .irq_= 10U, .clockHz_= 1843200U },
    Node { .name_= "virtio",  .compatible_= "virtio,mmio",         .base_= 0x10001000UL, .size_= 0x1000U,   .irq_= 1U,  .clockHz_= 0U       },
    Node { .name_= "clint",   .compatible_= "sifive,clint0",       .base_= 0x02000000UL, .size_= 0x10000U,  .irq_= 0U,  .clockHz_= 0U       },
    Node { .name_= "plic",    .compatible_= "sifive,plic-1.0.0",   .base_= 0x0c000000UL, .size_= 0x400000U, .irq_= 0U,  .clockHz_= 0U       },
    Node { .name_= "aplic_s", .compatible_= "riscv,aplic",         .base_= 0x0d000000UL, .size_= 0x8000U,   .irq_= 0U,  .clockHz_= 0U       },
};

static_assert(std::to_underlying(NodeId::APLIC_S) + 1U == G_NODES.size(), "NodeId must cover every node");

constexpr const Node &GET(NodeId id) noexcept
{
    return G_NODES[std::to_underlying(id)];
}

} // namespace qemu
} // namespace dts
