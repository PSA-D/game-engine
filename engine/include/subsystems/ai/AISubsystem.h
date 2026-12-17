#pragma once

#include "AgentDesc.h"
#include "AgentHandle.h"
#include "NavAgent.h"
#include "NavGraph.h"

#include <memory>
#include <optional>
#include <vector>

namespace engine
{
    class Scene;
} // namespace engine

namespace engine::subsystems
{
    class IPathFinder;

    class AISubsystem
    {
    public:
        AISubsystem();
        explicit AISubsystem(std::unique_ptr<IPathFinder> pathFinder);
        ~AISubsystem();
        AISubsystem(const AISubsystem&) = delete;
        AISubsystem& operator=(const AISubsystem&) = delete;
        AISubsystem(AISubsystem&&) = delete;
        AISubsystem& operator=(AISubsystem&&) = delete;

        [[nodiscard]] AgentHandle createAgent(const AgentDesc& description = {});
        [[nodiscard]] bool destroyAgent(AgentHandle handle) noexcept;
        [[nodiscard]] std::optional<AgentState> getAgentState(AgentHandle handle) const noexcept;
        [[nodiscard]] std::optional<AgentBehavior> getAgentBehavior(AgentHandle handle) const noexcept;
        // Node IDs still to visit in the last planned path; nullopt means an invalid handle.
        [[nodiscard]] std::optional<std::vector<std::uint32_t>> getAgentPath(AgentHandle handle) const;

        [[nodiscard]] bool setAgentPosition(AgentHandle handle, Vector2 position);
        [[nodiscard]] bool setAgentTargetPosition(AgentHandle handle, Vector2 target);
        [[nodiscard]] bool clearAgentTarget(AgentHandle handle) noexcept;
        [[nodiscard]] bool setAgentSpeed(AgentHandle handle, float speed);
        [[nodiscard]] bool setAgentArriveDistance(AgentHandle handle, float distance);
        [[nodiscard]] bool setAgentBehavior(AgentHandle handle, AgentBehavior behavior);
        [[nodiscard]] bool setAgentPatrolPoints(AgentHandle handle, std::vector<Vector2> points);
        [[nodiscard]] bool setAgentRules(AgentHandle handle, std::vector<TransitionRule> rules);

        [[nodiscard]] NavGraph& getNavGraph() noexcept;
        [[nodiscard]] const NavGraph& getNavGraph() const noexcept;
        [[nodiscard]] ObstacleHandle addObstacle(Vector2 position,
                                                 ObstacleShape shape,
                                                 float radius = 0.0F,
                                                 Vector2 size = {},
                                                 std::vector<Vector2> vertices = {});
        [[nodiscard]] bool moveObstacle(ObstacleHandle obstacle, Vector2 position);
        [[nodiscard]] bool removeObstacle(ObstacleHandle obstacle) noexcept;

        void update(float deltaTime, Scene& scene);

    private:
        [[nodiscard]] NavAgent* resolve(AgentHandle handle) noexcept;
        [[nodiscard]] const NavAgent* resolve(AgentHandle handle) const noexcept;

        std::unique_ptr<IPathFinder> pathFinder;
        NavGraph navGraph;
        std::vector<NavAgent> agents;
    };
} // namespace engine::subsystems
