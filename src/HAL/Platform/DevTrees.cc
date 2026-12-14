#include "Platform/DevTrees.hh"

namespace dts {

const Node *Find(std::span<const Node> nodes, std::string_view name)
{
    for(const Node &node: nodes) {
        if(node.name_ == name) {
            return &node;
        }
    }
    return nullptr;
}

const Node *FindByCompatible(std::span<const Node> nodes, std::string_view compatible)
{
    for(const Node &node: nodes) {
        if(node.compatible_ == compatible) {
            return &node;
        }
    }
    return nullptr;
}

} // namespace dts
