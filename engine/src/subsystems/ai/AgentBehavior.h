#pragma once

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

    using AgentState = AgentBehavior;
} // namespace engine::subsystems
