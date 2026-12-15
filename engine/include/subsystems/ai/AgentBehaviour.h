#pragma once

#include "AgentBehavior.h"

namespace engine::subsystems
{
    class IPathFinder;
    class NavAgent;
    class NavGraph;

    class AgentBehaviour
    {
    public:
        virtual ~AgentBehaviour() = default;

        virtual void onEnter(NavAgent&) {}
        virtual void onUpdate(NavAgent& agent,
                              float deltaTime,
                              const NavGraph& graph,
                              const IPathFinder& pathFinder) = 0;
        virtual void onExit(NavAgent&) {}
    };
} // namespace engine::subsystems
