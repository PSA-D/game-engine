#pragma once

#include "NavGraph.h"
#include "PathResult.h"

#include "utils/Vector2.h"

#include <optional>

namespace engine::subsystems
{
    class IPathFinder
    {
    public:
        virtual ~IPathFinder() = default;

        [[nodiscard]] virtual std::optional<PathResult> findPath(const NavGraph& graph,
                                                                 Vector2 start,
                                                                 Vector2 goal) const = 0;
    };
} // namespace engine::subsystems
