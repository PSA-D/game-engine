#pragma once

#include "subsystems/ai/IPathFinder.h"

namespace engine::subsystems
{
    class AStarPathFinder final : public IPathFinder
    {
    public:
        [[nodiscard]] std::optional<PathResult> findPath(const NavGraph& graph,
                                                         Vector2 start,
                                                         Vector2 goal) const override;

        [[nodiscard]] static double heuristic(Vector2 from, Vector2 to) noexcept;
    };
} // namespace engine::subsystems
