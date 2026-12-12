#pragma once

#include "utils/Vector2.h"

#include <cstddef>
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

    enum class ObstacleShape : std::uint8_t
    {
        Circle,
        Box,
        Polygon,
    };

    using ShapeType = ObstacleShape;

    struct ObstacleHandle
    {
        static constexpr std::uint32_t invalidId{std::numeric_limits<std::uint32_t>::max()};

        std::uint32_t id{invalidId};
        std::uint32_t generation{0};

        friend bool operator==(const ObstacleHandle&, const ObstacleHandle&) = default;
    };

    struct NavObstacle
    {
        Vector2 position{};
        float radius{0.0F};
        Vector2 size{};
        ObstacleShape shape{ObstacleShape::Circle};
        std::vector<Vector2> vertices;
        bool active{true};
        std::uint32_t generation{0};
        bool inUse{false};
    };

    class NavGraph
    {
    public:
        static constexpr std::uint32_t invalidNodeId{std::numeric_limits<std::uint32_t>::max()};

        [[nodiscard]] std::uint32_t addNode(Vector2 position);
        [[nodiscard]] bool addEdge(std::uint32_t from, std::uint32_t to, float weight, bool bidirectional = false);
        [[nodiscard]] std::optional<Vector2> getNodePosition(std::uint32_t id) const noexcept;
        [[nodiscard]] const std::vector<NavEdge>& getNeighbors(std::uint32_t id) const noexcept;
        [[nodiscard]] bool isNodeBlocked(std::uint32_t id) const noexcept;
        [[nodiscard]] bool isNodeAvailable(std::uint32_t id) const noexcept;
        [[nodiscard]] bool isWalkable(std::uint32_t id) const noexcept;
        [[nodiscard]] bool setNodeDisabled(std::uint32_t id, bool disabled) noexcept;
        [[nodiscard]] std::optional<std::uint32_t> getNearestNode(Vector2 position) const noexcept;
        [[nodiscard]] std::optional<std::uint32_t> getNearestNode(Vector2 position, float radius) const noexcept;
        [[nodiscard]] std::vector<std::uint32_t> getNodesInRadius(Vector2 position, float radius) const;
        [[nodiscard]] std::size_t getNodeCount() const noexcept;
        [[nodiscard]] std::uint32_t getVersion() const noexcept;

        [[nodiscard]] ObstacleHandle addObstacle(Vector2 position,
                                                 ObstacleShape shape,
                                                 float radius = 0.0F,
                                                 Vector2 size = {},
                                                 std::vector<Vector2> vertices = {});
        [[nodiscard]] bool moveObstacle(ObstacleHandle obstacle, Vector2 position);
        [[nodiscard]] bool removeObstacle(ObstacleHandle obstacle) noexcept;
        [[nodiscard]] bool setObstacleActive(ObstacleHandle obstacle, bool active) noexcept;
        [[nodiscard]] std::optional<NavObstacle> getObstacle(ObstacleHandle obstacle) const noexcept;
        void recomputeBlocked();
        void clear() noexcept;

    private:
        [[nodiscard]] bool isValid(ObstacleHandle obstacle) const noexcept;
        [[nodiscard]] bool contains(const NavObstacle& obstacle, Vector2 point) const noexcept;
        [[nodiscard]] bool recomputeBlockedInternal() noexcept;
        void touch() noexcept;

        std::vector<Vector2> nodePositions;
        std::vector<bool> nodeBlocked;
        std::vector<bool> nodeDisabled;
        std::vector<std::vector<NavEdge>> edges;
        std::vector<NavObstacle> obstacles;
        std::uint32_t version{0};
    };
} // namespace engine::subsystems
