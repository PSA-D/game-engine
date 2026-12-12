#include "NavGraph.h"

#include <cmath>
#include <stdexcept>

namespace engine::subsystems
{
    std::uint32_t NavGraph::addNode(Vector2 position)
    {
        if (!std::isfinite(position.x) || !std::isfinite(position.y))
            throw std::invalid_argument("NavGraph::addNode: positie moet eindig zijn");
        if (nodePositions.size() >= invalidNodeId)
            throw std::overflow_error("NavGraph::addNode: node-id ruimte is op");

        const auto id = static_cast<std::uint32_t>(nodePositions.size());
        nodePositions.push_back(position);
        edges.emplace_back();
        nodeDisabled.push_back(false);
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

    bool NavGraph::isNodeAvailable(std::uint32_t id) const noexcept
    {
        return id < nodeDisabled.size() && !nodeDisabled[id];
    }

    bool NavGraph::setNodeDisabled(std::uint32_t id, bool disabled) noexcept
    {
        if (id >= nodeDisabled.size())
            return false;
        nodeDisabled[id] = disabled;
        return true;
    }

    std::optional<std::uint32_t> NavGraph::getNearestNode(Vector2 position) const noexcept
    {
        if (!std::isfinite(position.x) || !std::isfinite(position.y))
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

    std::size_t NavGraph::getNodeCount() const noexcept
    {
        return nodePositions.size();
    }

    void NavGraph::clear() noexcept
    {
        nodePositions.clear();
        edges.clear();
        nodeDisabled.clear();
    }
} // namespace engine::subsystems
