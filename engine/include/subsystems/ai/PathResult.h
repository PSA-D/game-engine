#pragma once

#include <cstdint>
#include <vector>

namespace engine::subsystems
{
    struct PathResult
    {
        std::vector<std::uint32_t> path;
        float totalCost{0.0F};

        friend bool operator==(const PathResult&, const PathResult&) = default;
    };
} // namespace engine::subsystems
