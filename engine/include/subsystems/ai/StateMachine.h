#pragma once

#include "AgentBehavior.h"
#include "AgentBehaviour.h"

#include <functional>
#include <map>
#include <memory>
#include <vector>

namespace engine::subsystems
{
    class IPathFinder;
    class NavAgent;
    class NavGraph;

    using AiCondition = std::function<bool(const NavAgent&)>;

    struct TransitionRule
    {
        AgentBehavior from{AgentBehavior::Idle};
        AgentBehavior to{AgentBehavior::Idle};
        AiCondition condition;
    };

    class StateMachine
    {
    public:
        using StateMap = std::map<AgentBehavior, std::unique_ptr<AgentBehaviour>>;

        StateMachine();
        StateMachine(AgentBehavior initial, StateMap states);
        StateMachine(const StateMachine&) = delete;
        StateMachine& operator=(const StateMachine&) = delete;
        StateMachine(StateMachine&&) noexcept = default;
        StateMachine& operator=(StateMachine&&) noexcept = default;

        void update(NavAgent& agent, float deltaTime, const NavGraph& graph, const IPathFinder& pathFinder);
        void changeState(AgentBehavior state, NavAgent& agent);
        void addRule(TransitionRule rule);
        void setRules(std::vector<TransitionRule> newRules);
        [[nodiscard]] bool evaluate(const TransitionRule& rule, const NavAgent& agent) const;
        [[nodiscard]] AgentBehavior getCurrent() const noexcept;
        [[nodiscard]] float getTimeInState() const noexcept;

    private:
        StateMap states;
        std::vector<TransitionRule> rules;
        AgentBehavior current{AgentBehavior::Idle};
        float timeInState{0.0F};
    };
} // namespace engine::subsystems
