#pragma once

#include "AgentBehavior.h"
#include "AgentDesc.h"
#include "PathResult.h"
#include "StateMachine.h"
#include "utils/Vector2.h"

#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

namespace engine::subsystems
{
    class IPathFinder;
    class NavGraph;

    class NavAgent
    {
    public:
        NavAgent();
        explicit NavAgent(const AgentDesc& description);
        NavAgent(const NavAgent&) = delete;
        NavAgent& operator=(const NavAgent&) = delete;
        NavAgent(NavAgent&&) noexcept = default;
        NavAgent& operator=(NavAgent&&) noexcept = default;

        void update(float deltaTime, const NavGraph& graph, const IPathFinder& pathFinder);
        [[nodiscard]] bool replan(Vector2 destination, const NavGraph& graph, const IPathFinder& pathFinder);
        [[nodiscard]] bool moveTo(Vector2 destination, const NavGraph& graph, const IPathFinder& pathFinder);
        void applySettings(const AgentDesc& description);

        void setBehavior(AgentBehavior behavior);
        [[nodiscard]] AgentBehavior getBehavior() const noexcept;
        void setInUse(bool inUse) noexcept;
        [[nodiscard]] bool isInUse() const noexcept;
        [[nodiscard]] std::uint32_t getGeneration() const noexcept;

        void setPosition(Vector2 position);
        [[nodiscard]] Vector2 getPosition() const noexcept;
        [[nodiscard]] Vector2 getVelocity() const noexcept;
        void setSpeed(float speed);
        [[nodiscard]] float getSpeed() const noexcept;
        void setArriveDistance(float distance);
        [[nodiscard]] float getArriveDistance() const noexcept;

        void setTargetPosition(Vector2 target);
        void clearTarget() noexcept;
        [[nodiscard]] Vector2 getTargetPosition() const noexcept;
        [[nodiscard]] bool hasTarget() const noexcept;
        [[nodiscard]] float distanceToTarget() const noexcept;

        void setPatrolPoints(std::vector<Vector2> points);
        [[nodiscard]] const std::vector<Vector2>& getPatrolPoints() const noexcept;
        [[nodiscard]] std::optional<Vector2> nextPatrolPoint() const noexcept;
        [[nodiscard]] std::size_t getPatrolIndex() const noexcept;

        [[nodiscard]] const std::vector<std::uint32_t>& getPath() const noexcept;
        [[nodiscard]] std::size_t getPathIndex() const noexcept;
        [[nodiscard]] bool hasPath() const noexcept;
        [[nodiscard]] bool hasReachedTarget() const noexcept;
        [[nodiscard]] bool hasArrived() const noexcept;
        [[nodiscard]] std::uint32_t getGraphVersion() const noexcept;
        [[nodiscard]] StateMachine& getStateMachine() noexcept;
        [[nodiscard]] const StateMachine& getStateMachine() const noexcept;

        [[nodiscard]] bool needsReplan(Vector2 destination, const NavGraph& graph) const noexcept;
        [[nodiscard]] bool hasPlannedDestination() const noexcept;
        [[nodiscard]] Vector2 getPlannedDestination() const noexcept;
        void clearRoute() noexcept;
        void stop() noexcept;
        void setPatrolIndex(std::size_t index) noexcept;

    private:
        friend class StateMachine;

        void moveAlongPath(float deltaTime, const NavGraph& graph);
        static void validateDescription(const AgentDesc& description);

        Vector2 position{};
        Vector2 velocity{};
        float speed{1.0F};
        float arriveDistance{0.05F};
        Vector2 target{};
        bool targetIsSet{false};
        std::vector<Vector2> patrolPoints;
        std::size_t patrolIndex{0};
        std::vector<std::uint32_t> path;
        std::size_t pathIndex{0};
        std::uint32_t graphVersion{std::numeric_limits<std::uint32_t>::max()};
        Vector2 plannedDestination{};
        bool plannedDestinationIsSet{false};
        bool reachedTarget{false};
        std::uint32_t generation{0};
        bool inUse{false};
        bool hasBeenUsed{false};
        StateMachine stateMachine;
    };
} // namespace engine::subsystems
