#pragma once

#include "AgentBehavior.h"
#include "StateMachine.h"
#include "utils/Vector2.h"

#include <vector>

namespace engine::subsystems
{
    struct AgentDesc
    {
        Vector2 position{};
        float speed{1.0F};
        float arriveDistance{0.05F};
        AgentBehavior behavior{AgentBehavior::Idle};
        Vector2 target{};
        bool hasTarget{false};
        std::vector<Vector2> patrolPoints;
        std::vector<TransitionRule> rules;
    };
} // namespace engine::subsystems
