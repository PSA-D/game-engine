#include "NavGraph.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace engine::subsystems
{
    namespace
    {
        bool isFinite(Vector2 value)
        {
            return std::isfinite(value.x) && std::isfinite(value.y);
        }

        bool isPositive(Vector2 value)
        {
            return isFinite(value) && value.x > 0.0F && value.y > 0.0F;
        }
    } // namespace

    std::uint32_t NavGraph::addNode(Vector2 position)
    {
        if (!isFinite(position))
            throw std::invalid_argument("NavGraph::addNode: positie moet eindig zijn");
        if (nodePositions.size() >= invalidNodeId)
            throw std::overflow_error("NavGraph::addNode: node-id ruimte is op");

        const auto id = static_cast<std::uint32_t>(nodePositions.size());
        nodePositions.push_back(position);
        nodeBlocked.push_back(false);
        nodeDisabled.push_back(false);
        edges.emplace_back();
        static_cast<void>(recomputeBlockedInternal());
        touch();
        return id;
    }

    bool NavGraph::addEdge(std::uint32_t from, std::uint32_t to, float weight, bool bidirectional)
    {
        if (from >= edges.size() || to >= edges.size())
            return false;
        if (!std::isfinite(weight) || weight < 0.0F)
            throw std::invalid_argument("NavGraph::addEdge: weight moet eindig en niet-negatief zijn");

        edges[from].push_back({to, weight});
        if (bidirectional && from != to)
            edges[to].push_back({from, weight});
        touch();
        return true;
    }

    std::optional<Vector2> NavGraph::getNodePosition(std::uint32_t id) const noexcept
    {
        if (id >= nodePositions.size())
            return std::nullopt;
        return nodePositions[id];
    }

    const std::vector<NavEdge>& NavGraph::getNeighbors(std::uint32_t id) const noexcept
    {
        static const std::vector<NavEdge> empty;
        if (id >= edges.size())
            return empty;
        return edges[id];
    }

    bool NavGraph::isNodeBlocked(std::uint32_t id) const noexcept
    {
        return id >= nodeBlocked.size() || nodeBlocked[id];
    }

    bool NavGraph::isNodeAvailable(std::uint32_t id) const noexcept
    {
        return id < nodeDisabled.size() && !nodeDisabled[id] && !nodeBlocked[id];
    }

    bool NavGraph::isWalkable(std::uint32_t id) const noexcept
    {
        return isNodeAvailable(id);
    }

    bool NavGraph::setNodeDisabled(std::uint32_t id, bool disabled) noexcept
    {
        if (id >= nodeDisabled.size())
            return false;
        if (nodeDisabled[id] != disabled)
        {
            nodeDisabled[id] = disabled;
            touch();
        }
        return true;
    }

    std::optional<std::uint32_t> NavGraph::getNearestNode(Vector2 position) const noexcept
    {
        if (!isFinite(position))
            return std::nullopt;

        std::optional<std::uint32_t> nearest;
        double nearestDistance = std::numeric_limits<double>::infinity();
        for (std::uint32_t id = 0; id < nodePositions.size(); ++id)
        {
            if (!isNodeAvailable(id))
                continue;

            const double dx = static_cast<double>(nodePositions[id].x) - position.x;
            const double dy = static_cast<double>(nodePositions[id].y) - position.y;
            const double distance = std::hypot(dx, dy);
            if (distance < nearestDistance)
            {
                nearest = id;
                nearestDistance = distance;
            }
        }
        return nearest;
    }

    std::optional<std::uint32_t> NavGraph::getNearestNode(Vector2 position, float radius) const noexcept
    {
        if (!std::isfinite(radius) || radius < 0.0F)
            return std::nullopt;

        const auto nearest = getNearestNode(position);
        if (!nearest.has_value())
            return std::nullopt;

        const Vector2 nearestPosition = nodePositions[*nearest];
        const double dx = static_cast<double>(nearestPosition.x) - position.x;
        const double dy = static_cast<double>(nearestPosition.y) - position.y;
        if (std::hypot(dx, dy) > radius)
            return std::nullopt;
        return nearest;
    }

    std::vector<std::uint32_t> NavGraph::getNodesInRadius(Vector2 position, float radius) const
    {
        std::vector<std::uint32_t> result;
        if (!isFinite(position) || !std::isfinite(radius) || radius < 0.0F)
            return result;

        const double radiusSquared = static_cast<double>(radius) * radius;
        for (std::uint32_t id = 0; id < nodePositions.size(); ++id)
        {
            if (!isNodeAvailable(id))
                continue;

            const double dx = static_cast<double>(nodePositions[id].x) - position.x;
            const double dy = static_cast<double>(nodePositions[id].y) - position.y;
            if (dx * dx + dy * dy <= radiusSquared)
                result.push_back(id);
        }
        return result;
    }

    std::size_t NavGraph::getNodeCount() const noexcept
    {
        return nodePositions.size();
    }

    std::uint32_t NavGraph::getVersion() const noexcept
    {
        return version;
    }

    ObstacleHandle NavGraph::addObstacle(Vector2 position,
                                         ObstacleShape shape,
                                         float radius,
                                         Vector2 size,
                                         std::vector<Vector2> vertices)
    {
        if (!isFinite(position))
            throw std::invalid_argument("NavGraph::addObstacle: positie moet eindig zijn");
        switch (shape)
        {
        case ObstacleShape::Circle:
            if (!std::isfinite(radius) || radius <= 0.0F)
                throw std::invalid_argument("NavGraph::addObstacle: radius moet groter dan 0 zijn");
            break;
        case ObstacleShape::Box:
            if (!isPositive(size))
                throw std::invalid_argument("NavGraph::addObstacle: size moet eindig en groter dan 0 zijn");
            break;
        case ObstacleShape::Polygon:
            if (vertices.size() < 3 ||
                !std::all_of(vertices.begin(), vertices.end(), isFinite))
                throw std::invalid_argument("NavGraph::addObstacle: polygon moet minstens 3 eindige vertices hebben");
            break;
        default:
            throw std::invalid_argument("NavGraph::addObstacle: onbekende obstacle shape");
        }

        auto slot = std::find_if(obstacles.begin(), obstacles.end(), [](const NavObstacle& candidate)
                                 { return !candidate.inUse &&
                                          candidate.generation != std::numeric_limits<std::uint32_t>::max(); });
        if (slot == obstacles.end())
        {
            if (obstacles.size() >= ObstacleHandle::invalidId)
                throw std::overflow_error("NavGraph::addObstacle: obstacle-id ruimte is op");
            obstacles.push_back({});
            slot = std::prev(obstacles.end());
        }

        slot->position = position;
        slot->radius = radius;
        slot->size = size;
        slot->shape = shape;
        slot->vertices = std::move(vertices);
        slot->active = true;
        slot->inUse = true;
        const auto id = static_cast<std::uint32_t>(std::distance(obstacles.begin(), slot));

        static_cast<void>(recomputeBlockedInternal());
        touch();
        return {id, slot->generation};
    }

    bool NavGraph::moveObstacle(ObstacleHandle obstacle, Vector2 position)
    {
        if (!isValid(obstacle))
            return false;
        if (!isFinite(position))
            throw std::invalid_argument("NavGraph::moveObstacle: positie moet eindig zijn");

        NavObstacle& entry = obstacles[obstacle.id];
        if (entry.position == position)
            return true;

        entry.position = position;
        static_cast<void>(recomputeBlockedInternal());
        touch();
        return true;
    }

    bool NavGraph::removeObstacle(ObstacleHandle obstacle) noexcept
    {
        if (!isValid(obstacle))
            return false;

        NavObstacle& entry = obstacles[obstacle.id];
        entry.active = false;
        entry.inUse = false;
        if (entry.generation != std::numeric_limits<std::uint32_t>::max())
            ++entry.generation;
        static_cast<void>(recomputeBlockedInternal());
        touch();
        return true;
    }

    bool NavGraph::setObstacleActive(ObstacleHandle obstacle, bool active) noexcept
    {
        if (!isValid(obstacle))
            return false;

        NavObstacle& entry = obstacles[obstacle.id];
        if (entry.active != active)
        {
            entry.active = active;
            static_cast<void>(recomputeBlockedInternal());
            touch();
        }
        return true;
    }

    std::optional<NavObstacle> NavGraph::getObstacle(ObstacleHandle obstacle) const noexcept
    {
        if (!isValid(obstacle))
            return std::nullopt;
        return obstacles[obstacle.id];
    }

    void NavGraph::recomputeBlocked()
    {
        if (recomputeBlockedInternal())
            touch();
    }

    void NavGraph::clear() noexcept
    {
        const bool changed = !nodePositions.empty() ||
                             std::any_of(obstacles.begin(), obstacles.end(), [](const NavObstacle& obstacle)
                                         { return obstacle.inUse; });
        nodePositions.clear();
        nodeBlocked.clear();
        nodeDisabled.clear();
        edges.clear();
        for (NavObstacle& obstacle : obstacles)
        {
            if (!obstacle.inUse)
                continue;
            obstacle.inUse = false;
            obstacle.active = false;
            if (obstacle.generation != std::numeric_limits<std::uint32_t>::max())
                ++obstacle.generation;
        }
        if (changed)
            touch();
    }

    bool NavGraph::isValid(ObstacleHandle obstacle) const noexcept
    {
        return obstacle.id < obstacles.size() && obstacles[obstacle.id].inUse &&
               obstacles[obstacle.id].generation == obstacle.generation;
    }

    bool NavGraph::contains(const NavObstacle& obstacle, Vector2 point) const noexcept
    {
        const double dx = static_cast<double>(point.x) - obstacle.position.x;
        const double dy = static_cast<double>(point.y) - obstacle.position.y;
        if (obstacle.shape == ObstacleShape::Circle)
            return std::hypot(dx, dy) <= obstacle.radius;

        if (obstacle.shape == ObstacleShape::Box)
            return std::abs(dx) <= static_cast<double>(obstacle.size.x) / 2.0 &&
                   std::abs(dy) <= static_cast<double>(obstacle.size.y) / 2.0;

        bool inside = false;
        for (std::size_t current = 0, previous = obstacle.vertices.size() - 1;
             current < obstacle.vertices.size();
             previous = current++)
        {
            const Vector2 first = obstacle.vertices[previous];
            const Vector2 second = obstacle.vertices[current];
            const double x = dx;
            const double y = dy;
            const double cross = (x - first.x) * (second.y - first.y) -
                                 (y - first.y) * (second.x - first.x);
            if (std::abs(cross) <= 1.0e-9 &&
                x >= std::min(first.x, second.x) && x <= std::max(first.x, second.x) &&
                y >= std::min(first.y, second.y) && y <= std::max(first.y, second.y))
                return true;

            if ((first.y > y) != (second.y > y) &&
                x < (static_cast<double>(second.x - first.x) * (y - first.y) /
                         static_cast<double>(second.y - first.y) +
                     first.x))
            {
                inside = !inside;
            }
        }
        return inside;
    }

    bool NavGraph::recomputeBlockedInternal() noexcept
    {
        bool changed = false;
        for (std::size_t node = 0; node < nodePositions.size(); ++node)
        {
            const bool blocked = std::any_of(obstacles.begin(),
                                             obstacles.end(),
                                             [this, node](const NavObstacle& obstacle)
                                             { return obstacle.inUse && obstacle.active &&
                                                      contains(obstacle, nodePositions[node]); });
            if (nodeBlocked[node] != blocked)
            {
                nodeBlocked[node] = blocked;
                changed = true;
            }
        }
        return changed;
    }

    void NavGraph::touch() noexcept
    {
        ++version;
    }
} // namespace engine::subsystems
