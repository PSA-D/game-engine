#pragma once

#include "utils/Vector2.h"

#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

namespace engine::subsystems
{
    struct NavEdge
    {
        std::uint32_t to{0};
        float weight{0.0F};

        friend bool operator==(const NavEdge&, const NavEdge&) = default;
    };

    class NavGraph
    {
    public:
        static constexpr std::uint32_t invalidNodeId{std::numeric_limits<std::uint32_t>::max()};

        [[nodiscard]] std::uint32_t addNode(Vector2 position);
        [[nodiscard]] bool addEdge(std::uint32_t from, std::uint32_t to, float weight, bool bidirectional = false);
        [[nodiscard]] std::optional<Vector2> getNodePosition(std::uint32_t id) const noexcept;
        [[nodiscard]] const std::vector<NavEdge>& getNeighbors(std::uint32_t id) const noexcept;
        [[nodiscard]] bool isNodeAvailable(std::uint32_t id) const noexcept;
        [[nodiscard]] bool setNodeDisabled(std::uint32_t id, bool disabled) noexcept;
        [[nodiscard]] std::optional<std::uint32_t> getNearestNode(Vector2 position) const noexcept;
        [[nodiscard]] std::optional<std::uint32_t> getNearestNode(Vector2 position, float radius) const noexcept;
        [[nodiscard]] std::size_t getNodeCount() const noexcept;
        void clear() noexcept;

    private:
        std::vector<Vector2> nodePositions;
        std::vector<std::vector<NavEdge>> edges;
        std::vector<bool> nodeDisabled;
    };
} // namespace engine::subsystems
