#include "subsystems/ai/AISubsystem.h"

#include "AStarPathFinder.h"
#include "runtime/GameObject.h"
#include "runtime/Scene.h"
#include "subsystems/ai/AiAgent.h"
#include "subsystems/ai/FollowTarget.h"

#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace engine::subsystems
{
    AISubsystem::AISubsystem()
        : AISubsystem(std::make_unique<AStarPathFinder>())
    {
    }

    AISubsystem::AISubsystem(std::unique_ptr<IPathFinder> pathFinder)
        : pathFinder(std::move(pathFinder))
    {
        if (this->pathFinder == nullptr)
            throw std::invalid_argument("AISubsystem: pathfinder mag niet nullptr zijn");
    }

    AISubsystem::~AISubsystem() = default;

    AgentHandle AISubsystem::createAgent(const AgentDesc& description)
    {
        for (std::uint32_t id = 0; id < agents.size(); ++id)
        {
            NavAgent& candidate = agents[id];
            if (candidate.isInUse() || candidate.getGeneration() == std::numeric_limits<std::uint32_t>::max())
                continue;

            candidate.applySettings(description);
            candidate.setInUse(true);
            return {id, candidate.getGeneration()};
        }

        if (agents.size() >= AgentHandle::invalidId)
            throw std::overflow_error("AISubsystem::createAgent: agent-id ruimte is op");

        const auto id = static_cast<std::uint32_t>(agents.size());
        agents.emplace_back(description);
        agents.back().setInUse(true);
        return {id, agents.back().getGeneration()};
    }

    bool AISubsystem::destroyAgent(AgentHandle handle) noexcept
    {
        NavAgent* agent = resolve(handle);
        if (agent == nullptr)
            return false;
        agent->setInUse(false);
        return true;
    }

    std::optional<AgentState> AISubsystem::getAgentState(AgentHandle handle) const noexcept
    {
        const NavAgent* agent = resolve(handle);
        if (agent == nullptr)
            return std::nullopt;
        return AgentState{agent->getPosition(), agent->getVelocity(), agent->hasPath(), agent->hasReachedTarget()};
    }

    std::optional<AgentBehavior> AISubsystem::getAgentBehavior(AgentHandle handle) const noexcept
    {
        const NavAgent* agent = resolve(handle);
        if (agent == nullptr)
            return std::nullopt;
        return agent->getBehavior();
    }

    bool AISubsystem::setAgentPosition(AgentHandle handle, Vector2 position)
    {
        NavAgent* agent = resolve(handle);
        if (agent == nullptr)
            return false;
        agent->setPosition(position);
        return true;
    }

    bool AISubsystem::setAgentTargetPosition(AgentHandle handle, Vector2 target)
    {
        NavAgent* agent = resolve(handle);
        if (agent == nullptr)
            return false;
        agent->setTargetPosition(target);
        return true;
    }

    bool AISubsystem::clearAgentTarget(AgentHandle handle) noexcept
    {
        NavAgent* agent = resolve(handle);
        if (agent == nullptr)
            return false;
        agent->clearTarget();
        return true;
    }

    bool AISubsystem::setAgentSpeed(AgentHandle handle, float speed)
    {
        NavAgent* agent = resolve(handle);
        if (agent == nullptr)
            return false;
        agent->setSpeed(speed);
        return true;
    }

    bool AISubsystem::setAgentArriveDistance(AgentHandle handle, float distance)
    {
        NavAgent* agent = resolve(handle);
        if (agent == nullptr)
            return false;
        agent->setArriveDistance(distance);
        return true;
    }

    bool AISubsystem::setAgentBehavior(AgentHandle handle, AgentBehavior behavior)
    {
        NavAgent* agent = resolve(handle);
        if (agent == nullptr)
            return false;
        agent->setBehavior(behavior);
        return true;
    }

    bool AISubsystem::setAgentPatrolPoints(AgentHandle handle, std::vector<Vector2> points)
    {
        NavAgent* agent = resolve(handle);
        if (agent == nullptr)
            return false;
        agent->setPatrolPoints(std::move(points));
        return true;
    }

    bool AISubsystem::setAgentRules(AgentHandle handle, std::vector<TransitionRule> rules)
    {
        NavAgent* agent = resolve(handle);
        if (agent == nullptr)
            return false;
        agent->getStateMachine().setRules(std::move(rules));
        return true;
    }

    NavGraph& AISubsystem::getNavGraph() noexcept
    {
        return navGraph;
    }

    const NavGraph& AISubsystem::getNavGraph() const noexcept
    {
        return navGraph;
    }

    ObstacleHandle AISubsystem::addObstacle(
        Vector2 position, ObstacleShape shape, float radius, Vector2 size, std::vector<Vector2> vertices)
    {
        return navGraph.addObstacle(position, shape, radius, size, std::move(vertices));
    }

    bool AISubsystem::moveObstacle(ObstacleHandle obstacle, Vector2 position)
    {
        return navGraph.moveObstacle(obstacle, position);
    }

    bool AISubsystem::removeObstacle(ObstacleHandle obstacle) noexcept
    {
        return navGraph.removeObstacle(obstacle);
    }

    void AISubsystem::update(float deltaTime, std::vector<Scene*>& scenes)
    {
        for (Scene* scene : scenes)
        {
            if (scene == nullptr)
            {
                continue;
            }

            std::vector<GameObject*> followers(agents.size(), nullptr);
            collectAgentFollowers(*scene, followers);
            syncFollowTargets(*scene, followers);
            updateAgentsAndTransforms(deltaTime, followers);
        }
    }

    void AISubsystem::collectAgentFollowers(Scene& scene, std::vector<GameObject*>& followers)
    {
        for (AiAgent* aiAgent : scene.findComponents<AiAgent>())
        {
            if (!aiAgent->isEnabled() || aiAgent->getOwner().isPendingDestroy())
            {
                continue;
            }

            const AgentHandle handle = aiAgent->getHandle();
            if (resolve(handle) != nullptr)
            {
                followers[handle.id] = &aiAgent->getOwner();
            }
        }
    }

    void AISubsystem::syncFollowTargets(Scene& scene, std::vector<GameObject*>& followers)
    {
        for (FollowTarget* followTarget : scene.findComponents<FollowTarget>())
        {
            if (!followTarget->isEnabled() || followTarget->getOwner().isPendingDestroy())
            {
                continue;
            }

            AgentHandle handle = followTarget->getAgent();
            if (!handle.isValid())
            {
                if (const AiAgent* aiAgent = followTarget->getOwner().getComponent<AiAgent>())
                {
                    handle = aiAgent->getHandle();
                }
            }

            NavAgent* agent = resolve(handle);
            if (agent == nullptr)
            {
                continue;
            }

            updateAgentTarget(scene, *agent, *followTarget);
            followers[handle.id] = &followTarget->getOwner();
        }
    }

    void AISubsystem::updateAgentTarget(Scene& scene, NavAgent& agent, const FollowTarget& followTarget) const
    {
        const auto targetId = followTarget.getTargetObjectId();
        if (!targetId.has_value())
        {
            agent.clearTarget();
            return;
        }

        GameObject* target = scene.findGameObject(*targetId);
        if (target == nullptr || target->isPendingDestroy())
        {
            agent.clearTarget();
            return;
        }

        if (agent.getBehavior() == AgentBehavior::Idle)
        {
            agent.setBehavior(AgentBehavior::Chase);
        }
        agent.setTargetPosition(target->getTransform().getWorldPosition());
    }

    void AISubsystem::updateAgentsAndTransforms(float deltaTime, const std::vector<GameObject*>& followers)
    {
        for (std::size_t id = 0; id < agents.size(); ++id)
        {
            NavAgent& agent = agents[id];
            if (!agent.isInUse())
            {
                continue;
            }

            agent.update(deltaTime, navGraph, *pathFinder);
            GameObject* owner = followers[id];
            if (owner == nullptr || owner->isPendingDestroy())
            {
                continue;
            }

            applyWorldPositionToOwner(*owner, agent.getPosition());
        }
    }

    void AISubsystem::applyWorldPositionToOwner(GameObject& owner, const Vector2& worldPosition)
    {
        Vector2 localPosition = worldPosition;
        if (GameObject* parent = owner.getParent())
        {
            const auto inverse = parent->getTransform().getWorldTransform().inverse();
            if (!inverse.has_value())
            {
                throw std::logic_error("AISubsystem::update: follower parent transform is not invertible");
            }

            localPosition = {
                inverse->at(0, 0) * worldPosition.x + inverse->at(0, 1) * worldPosition.y + inverse->at(0, 2),
                inverse->at(1, 0) * worldPosition.x + inverse->at(1, 1) * worldPosition.y + inverse->at(1, 2)};
        }

        owner.getTransform().setLocalPosition(localPosition);
    }

    NavAgent* AISubsystem::resolve(AgentHandle handle) noexcept
    {
        if (!handle.isValid() || handle.id >= agents.size())
            return nullptr;

        NavAgent& agent = agents[handle.id];
        if (!agent.isInUse() || agent.getGeneration() != handle.generation)
            return nullptr;
        return &agent;
    }

    const NavAgent* AISubsystem::resolve(AgentHandle handle) const noexcept
    {
        if (!handle.isValid() || handle.id >= agents.size())
            return nullptr;

        const NavAgent& agent = agents[handle.id];
        if (!agent.isInUse() || agent.getGeneration() != handle.generation)
            return nullptr;
        return &agent;
    }
} // namespace engine::subsystems
