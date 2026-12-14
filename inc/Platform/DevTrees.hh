/**
 * @file DevTrees.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Board-independent device-tree node model and lookup helpers.
 *
 * Drivers depend only on this header; a board supplies its own node table.
 *
 * @version 0.1
 * @ref
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <utility>

namespace dts {

/// One memory-mapped device node. Board tables fill this; drivers consume it.
struct Node {
    std::string_view name_;
    std::string_view compatible_;
    uintptr_t base_;
    uint32_t size_;
    uint16_t irq_;
    uint32_t clockHz_;

    [[nodiscard]] constexpr uintptr_t END() const { return base_ + size_; }
};

/**
 * Fixed-size, id-indexed node table with constexpr accessors.
 *
 * A board declares only its NodeId enum and the Node array; all lookups live
 * here, so adding a machine adds no boilerplate. Id must be a contiguous enum
 * starting at 0, so std::to_underlying(id) indexes the array directly.
 */
template <typename Id, size_t N>
class NodeTable {
private:
    std::array<Node, N> Nodes_;

public:
    static constexpr size_t COUNT= N;

public:
    constexpr explicit NodeTable(std::array<Node, N> nodes): Nodes_(nodes) { }

public:
    [[nodiscard]] constexpr const Node &GET(Id id) const { return Nodes_[std::to_underlying(id)]; }

    [[nodiscard]] constexpr uintptr_t BASE(Id id) const { return GET(id).base_; }

    [[nodiscard]] constexpr uint32_t SIZE(Id id) const { return GET(id).size_; }

    [[nodiscard]] constexpr uint16_t IRQ(Id id) const { return GET(id).irq_; }

    [[nodiscard]] constexpr uint32_t CLOCK(Id id) const { return GET(id).clockHz_; }

    [[nodiscard]] constexpr std::span<const Node> ALL() const { return Nodes_; }
};

/// First node whose name matches, or nullptr.
[[nodiscard]] const Node *Find(std::span<const Node> nodes, std::string_view name);

/// First node whose compatible string matches, or nullptr.
[[nodiscard]] const Node *FindByCompatible(std::span<const Node> nodes, std::string_view compatible);

} // namespace dts
