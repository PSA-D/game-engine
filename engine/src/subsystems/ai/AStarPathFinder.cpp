#include "AStarPathFinder.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>

namespace engine::subsystems
{
    double AStarPathFinder::heuristic(Vector2 from, Vector2 to) noexcept
    {
        return std::hypot(static_cast<double>(to.x) - from.x, static_cast<double>(to.y) - from.y);
    }

    std::optional<PathResult> AStarPathFinder::findPath(const NavGraph& graph, Vector2 start, Vector2 goal) const
    {
        const auto startId = graph.getNearestNode(start);
        const auto goalId = graph.getNearestNode(goal);
        if (!startId.has_value() || !goalId.has_value())
            return std::nullopt;

        const std::size_t nodeCount = graph.getNodeCount();
        const double infinity = std::numeric_limits<double>::infinity();
        double minimumCostPerDistance = infinity;

        for (std::uint32_t from = 0; from < nodeCount; ++from)
        {
            const auto fromPosition = graph.getNodePosition(from);
            for (const NavEdge& edge : graph.getNeighbors(from))
            {
                const auto toPosition = graph.getNodePosition(edge.to);
                if (!fromPosition.has_value() || !toPosition.has_value())
                    continue;

                const double distance = heuristic(*fromPosition, *toPosition);
                if (distance > 0.0)
                    minimumCostPerDistance =
                        std::min(minimumCostPerDistance, static_cast<double>(edge.weight) / distance);
            }
        }
        if (!std::isfinite(minimumCostPerDistance))
            minimumCostPerDistance = 0.0;

        struct QueueEntry
        {
            double estimatedTotalCost;
            double cost;
            std::uint32_t node;
        };
        const auto greater = [](const QueueEntry& lhs, const QueueEntry& rhs)
        {
            if (lhs.estimatedTotalCost != rhs.estimatedTotalCost)
                return lhs.estimatedTotalCost > rhs.estimatedTotalCost;
            if (lhs.cost != rhs.cost)
                return lhs.cost > rhs.cost;
            return lhs.node > rhs.node;
        };

        std::priority_queue<QueueEntry, std::vector<QueueEntry>, decltype(greater)> open{greater};
        std::vector<double> costs(nodeCount, infinity);
        std::vector<std::uint32_t> previous(nodeCount, NavGraph::invalidNodeId);
        costs[*startId] = 0.0;
        const Vector2 goalPosition = *graph.getNodePosition(*goalId);
        open.push({heuristic(*graph.getNodePosition(*startId), goalPosition) * minimumCostPerDistance, 0.0, *startId});

        while (!open.empty())
        {
            const QueueEntry current = open.top();
            open.pop();
            if (current.cost != costs[current.node])
                continue;
            if (current.node == *goalId)
                break;

            for (const NavEdge& edge : graph.getNeighbors(current.node))
            {
                if (!graph.isNodeAvailable(edge.to))
                    continue;

                const double candidateCost = current.cost + edge.weight;
                if (candidateCost >= costs[edge.to])
                    continue;

                costs[edge.to] = candidateCost;
                previous[edge.to] = current.node;
                const Vector2 nextPosition = *graph.getNodePosition(edge.to);
                const double estimate = candidateCost + heuristic(nextPosition, goalPosition) * minimumCostPerDistance;
                open.push({estimate, candidateCost, edge.to});
            }
        }

        if (!std::isfinite(costs[*goalId]) || costs[*goalId] > std::numeric_limits<float>::max())
            return std::nullopt;

        PathResult result;
        result.totalCost = static_cast<float>(costs[*goalId]);
        for (std::uint32_t node = *goalId; node != NavGraph::invalidNodeId; node = previous[node])
        {
            result.path.push_back(node);
            if (node == *startId)
                break;
            if (result.path.size() >= nodeCount)
                return std::nullopt;
        }
        if (result.path.back() != *startId)
            return std::nullopt;
        std::ranges::reverse(result.path);
        return result;
    }
} // namespace engine::subsystems
