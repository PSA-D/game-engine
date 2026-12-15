#pragma once

#include "utils/Vector2.h"

#include <cstdint>

namespace engine::subsystems
{
    enum class AgentBehavior : std::uint8_t
    {
        Idle,
        Patrol,
        Chase,
        Flee,
    };

    using AiStateId = AgentBehavior;

    struct AgentState
    {
        Vector2 position{};
        Vector2 velocity{};
        bool hasPath{false};
        bool reachedTarget{false};

        friend bool operator==(const AgentState&, const AgentState&) = default;
    };
} // namespace engine::subsystems
