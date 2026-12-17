#include "subsystems/ai/NavAgent.h"

#include "AStarPathFinder.h"
#include "subsystems/ai/IPathFinder.h"
#include "subsystems/ai/NavGraph.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <queue>
#include <stdexcept>
#include <utility>

namespace engine::subsystems
{
    namespace
    {
        bool isFinite(Vector2 value)
        {
            return std::isfinite(value.x) && std::isfinite(value.y);
        }

        double distanceBetween(Vector2 first, Vector2 second)
        {
            return std::hypot(static_cast<double>(second.x) - first.x, static_cast<double>(second.y) - first.y);
        }

        class IdleBehaviour final : public AgentBehaviour
        {
        public:
            void onEnter(NavAgent& agent) override
            {
                agent.stop();
            }

            void onUpdate(NavAgent& agent, float, const NavGraph&, const IPathFinder&) override
            {
                agent.stop();
            }
        };

        class PatrolBehaviour final : public AgentBehaviour
        {
        public:
            void onEnter(NavAgent& agent) override
            {
                agent.clearRoute();
            }

            void onUpdate(NavAgent& agent, float, const NavGraph& graph, const IPathFinder& pathFinder) override
            {
                const auto& points = agent.getPatrolPoints();
                if (points.empty())
                {
                    agent.stop();
                    return;
                }

                if (agent.hasReachedTarget() && agent.hasPlannedDestination())
                {
                    agent.setPatrolIndex((agent.getPatrolIndex() + 1) % points.size());
                    agent.clearRoute();
                }

                const Vector2 destination = points[agent.getPatrolIndex() % points.size()];
                if (agent.needsReplan(destination, graph))
                    static_cast<void>(agent.replan(destination, graph, pathFinder));
            }
        };

        class ChaseBehaviour final : public AgentBehaviour
        {
        public:
            void onEnter(NavAgent& agent) override
            {
                agent.clearRoute();
            }

            void onUpdate(NavAgent& agent, float, const NavGraph& graph, const IPathFinder& pathFinder) override
            {
                if (!agent.hasTarget())
                {
                    agent.stop();
                    return;
                }

                const Vector2 destination = agent.getTargetPosition();
                if (agent.needsReplan(destination, graph))
                    static_cast<void>(agent.replan(destination, graph, pathFinder));
            }
        };

        class FleeBehaviour final : public AgentBehaviour
        {
        public:
            void onEnter(NavAgent& agent) override
            {
                agent.clearRoute();
                hasPlannedTarget = false;
            }

            void onUpdate(NavAgent& agent, float, const NavGraph& graph, const IPathFinder& pathFinder) override
            {
                if (!agent.hasTarget())
                {
                    agent.stop();
                    hasPlannedTarget = false;
                    return;
                }

                const Vector2 target = agent.getTargetPosition();
                const auto targetNode = graph.getNearestNode(target);
                if (hasPlannedTarget && targetNode == previousTargetNode && graph.getVersion() == previousGraphVersion)
                {
                    if (lastAttemptHadRoute && agent.hasPlannedDestination())
                        return;
                    if (!lastAttemptHadRoute && !agent.hasPlannedDestination() &&
                        agent.getPosition() == previousPosition)
                        return;
                }

                hasPlannedTarget = true;
                previousTargetNode = targetNode;
                previousGraphVersion = graph.getVersion();
                previousPosition = agent.getPosition();

                std::optional<Vector2> destination;
                std::uint32_t selectedNode = NavGraph::invalidNodeId;
                double greatestDistance = -1.0;
                std::optional<std::uint32_t> start = graph.getNearestNode(agent.getPosition());
                if (!start.has_value())
                {
                    agent.clearRoute();
                    lastAttemptHadRoute = false;
                    return;
                }

                std::queue<std::uint32_t> frontier;
                std::vector<bool> visited(graph.getNodeCount(), false);
                frontier.push(*start);
                visited[*start] = true;
                while (!frontier.empty())
                {
                    const std::uint32_t node = frontier.front();
                    frontier.pop();
                    const auto nodePosition = graph.getNodePosition(node);
                    if (nodePosition.has_value())
                    {
                        const double separation = distanceBetween(*nodePosition, target);
                        if (!destination.has_value() || separation > greatestDistance ||
                            (separation == greatestDistance && node < selectedNode))
                        {
                            destination = *nodePosition;
                            selectedNode = node;
                            greatestDistance = separation;
                        }
                    }

                    for (const NavEdge& edge : graph.getNeighbors(node))
                    {
                        if (graph.isNodeAvailable(edge.to) && !visited[edge.to])
                        {
                            visited[edge.to] = true;
                            frontier.push(edge.to);
                        }
                    }
                }

                if (destination.has_value())
                    lastAttemptHadRoute = agent.replan(*destination, graph, pathFinder);
                else
                {
                    agent.clearRoute();
                    lastAttemptHadRoute = false;
                }
            }

        private:
            Vector2 previousPosition{};
            std::optional<std::uint32_t> previousTargetNode;
            std::uint32_t previousGraphVersion{0};
            bool hasPlannedTarget{false};
            bool lastAttemptHadRoute{false};
        };
    } // namespace

    StateMachine::StateMachine()
        : StateMachine(AgentBehavior::Idle,
                       []
                       {
                           StateMap result;
                           result.emplace(AgentBehavior::Idle, std::make_unique<IdleBehaviour>());
                           result.emplace(AgentBehavior::Patrol, std::make_unique<PatrolBehaviour>());
                           result.emplace(AgentBehavior::Chase, std::make_unique<ChaseBehaviour>());
                           result.emplace(AgentBehavior::Flee, std::make_unique<FleeBehaviour>());
                           return result;
                       }())
    {
    }

    StateMachine::StateMachine(AgentBehavior initial, StateMap initialStates)
        : states(std::move(initialStates))
        , current(initial)
    {
        if (states.find(current) == states.end())
            throw std::invalid_argument("StateMachine: initial state is niet beschikbaar");
    }

    void StateMachine::update(NavAgent& agent, float deltaTime, const NavGraph& graph, const IPathFinder& pathFinder)
    {
        if (std::isfinite(deltaTime) && deltaTime > 0.0F)
        {
            const double elapsed = static_cast<double>(timeInState) + deltaTime;
            timeInState = static_cast<float>(std::min(elapsed, static_cast<double>(std::numeric_limits<float>::max())));
        }

        for (const TransitionRule& rule : rules)
        {
            if (evaluate(rule, agent))
            {
                changeState(rule.to, agent);
                break;
            }
        }

        const auto currentState = states.find(current);
        if (currentState != states.end())
            currentState->second->onUpdate(agent, deltaTime, graph, pathFinder);
    }

    void StateMachine::changeState(AgentBehavior state, NavAgent& agent)
    {
        const auto nextState = states.find(state);
        if (nextState == states.end())
            throw std::invalid_argument("StateMachine::changeState: onbekende agent behavior");
        if (state == current)
            return;

        const auto currentState = states.find(current);
        if (currentState != states.end())
            currentState->second->onExit(agent);
        current = state;
        timeInState = 0.0F;
        nextState->second->onEnter(agent);
    }

    void StateMachine::addRule(TransitionRule rule)
    {
        if (states.find(rule.from) == states.end() || states.find(rule.to) == states.end() || !rule.condition)
            throw std::invalid_argument("StateMachine::addRule: ongeldige state of conditie");
        rules.push_back(std::move(rule));
    }

    void StateMachine::setRules(std::vector<TransitionRule> newRules)
    {
        for (const TransitionRule& rule : newRules)
        {
            if (states.find(rule.from) == states.end() || states.find(rule.to) == states.end() || !rule.condition)
                throw std::invalid_argument("StateMachine::setRules: ongeldige state of conditie");
        }
        rules = std::move(newRules);
    }

    bool StateMachine::evaluate(const TransitionRule& rule, const NavAgent& agent) const
    {
        return rule.from == current && rule.condition && rule.condition(agent);
    }

    AgentBehavior StateMachine::getCurrent() const noexcept
    {
        return current;
    }

    float StateMachine::getTimeInState() const noexcept
    {
        return timeInState;
    }

    NavAgent::NavAgent() = default;

    NavAgent::NavAgent(const AgentDesc& description)
    {
        applySettings(description);
    }

    void NavAgent::update(float deltaTime, const NavGraph& graph, const IPathFinder& pathFinder)
    {
        velocity = {};
        if (!inUse)
            return;

        stateMachine.update(*this, deltaTime, graph, pathFinder);
        if (!std::isfinite(deltaTime) || deltaTime <= 0.0F || speed <= 0.0F)
            return;
        moveAlongPath(deltaTime, graph);
    }

    bool NavAgent::replan(Vector2 destination, const NavGraph& graph, const IPathFinder& pathFinder)
    {
        if (!isFinite(destination))
            throw std::invalid_argument("NavAgent::replan: destination moet eindig zijn");

        const auto result = pathFinder.findPath(graph, position, destination);
        plannedDestination = destination;
        plannedDestinationIsSet = true;
        graphVersion = graph.getVersion();
        reachedTarget = false;
        pathIndex = 0;
        if (!result.has_value() || result->path.empty())
        {
            path.clear();
            velocity = {};
            return false;
        }

        for (const std::uint32_t node : result->path)
        {
            if (!graph.isNodeAvailable(node) || !graph.getNodePosition(node).has_value())
            {
                path.clear();
                velocity = {};
                return false;
            }
        }

        path = result->path;
        const auto firstPosition = graph.getNodePosition(path.front());
        if (firstPosition.has_value() &&
            (distanceBetween(position, *firstPosition) <= arriveDistance || path.size() > 1))
        {
            ++pathIndex;
        }
        reachedTarget = pathIndex >= path.size();
        return true;
    }

    bool NavAgent::moveTo(Vector2 destination, const NavGraph& graph, const IPathFinder& pathFinder)
    {
        setTargetPosition(destination);
        setBehavior(AgentBehavior::Chase);
        return replan(destination, graph, pathFinder);
    }

    void NavAgent::applySettings(const AgentDesc& description)
    {
        validateDescription(description);
        position = description.position;
        velocity = {};
        speed = description.speed;
        arriveDistance = description.arriveDistance;
        target = description.target;
        targetIsSet = description.hasTarget;
        patrolPoints = description.patrolPoints;
        patrolIndex = 0;
        stateMachine.setRules(description.rules);
        clearRoute();
        stateMachine.changeState(description.behavior, *this);
    }

    void NavAgent::setBehavior(AgentBehavior behavior)
    {
        stateMachine.changeState(behavior, *this);
    }

    AgentBehavior NavAgent::getBehavior() const noexcept
    {
        return stateMachine.getCurrent();
    }

    void NavAgent::setInUse(bool newInUse) noexcept
    {
        if (newInUse == inUse)
            return;
        if (!newInUse)
        {
            inUse = false;
            stop();
            return;
        }
        if (hasBeenUsed)
            ++generation;
        hasBeenUsed = true;
        inUse = true;
    }

    bool NavAgent::isInUse() const noexcept
    {
        return inUse;
    }

    std::uint32_t NavAgent::getGeneration() const noexcept
    {
        return generation;
    }

    void NavAgent::setPosition(Vector2 newPosition)
    {
        if (!isFinite(newPosition))
            throw std::invalid_argument("NavAgent::setPosition: positie moet eindig zijn");
        position = newPosition;
        velocity = {};
        clearRoute();
    }

    Vector2 NavAgent::getPosition() const noexcept
    {
        return position;
    }

    Vector2 NavAgent::getVelocity() const noexcept
    {
        return velocity;
    }

    void NavAgent::setSpeed(float newSpeed)
    {
        if (!std::isfinite(newSpeed) || newSpeed < 0.0F)
            throw std::invalid_argument("NavAgent::setSpeed: speed moet eindig en niet-negatief zijn");
        speed = newSpeed;
    }

    float NavAgent::getSpeed() const noexcept
    {
        return speed;
    }

    void NavAgent::setArriveDistance(float distance)
    {
        if (!std::isfinite(distance) || distance < 0.0F)
            throw std::invalid_argument("NavAgent::setArriveDistance: distance moet eindig en niet-negatief zijn");
        arriveDistance = distance;
        clearRoute();
    }

    float NavAgent::getArriveDistance() const noexcept
    {
        return arriveDistance;
    }

    void NavAgent::setTargetPosition(Vector2 newTarget)
    {
        if (!isFinite(newTarget))
            throw std::invalid_argument("NavAgent::setTargetPosition: target moet eindig zijn");
        target = newTarget;
        targetIsSet = true;
    }

    void NavAgent::clearTarget() noexcept
    {
        targetIsSet = false;
    }

    Vector2 NavAgent::getTargetPosition() const noexcept
    {
        return target;
    }

    bool NavAgent::hasTarget() const noexcept
    {
        return targetIsSet;
    }

    float NavAgent::distanceToTarget() const noexcept
    {
        if (!targetIsSet)
            return std::numeric_limits<float>::infinity();
        return static_cast<float>(distanceBetween(position, target));
    }

    void NavAgent::setPatrolPoints(std::vector<Vector2> points)
    {
        if (!std::all_of(points.begin(), points.end(), isFinite))
            throw std::invalid_argument("NavAgent::setPatrolPoints: punten moeten eindig zijn");
        patrolPoints = std::move(points);
        patrolIndex = 0;
        clearRoute();
    }

    const std::vector<Vector2>& NavAgent::getPatrolPoints() const noexcept
    {
        return patrolPoints;
    }

    std::optional<Vector2> NavAgent::nextPatrolPoint() const noexcept
    {
        if (patrolPoints.empty())
            return std::nullopt;
        return patrolPoints[patrolIndex % patrolPoints.size()];
    }

    std::size_t NavAgent::getPatrolIndex() const noexcept
    {
        return patrolIndex;
    }

    const std::vector<std::uint32_t>& NavAgent::getPath() const noexcept
    {
        return path;
    }

    std::size_t NavAgent::getPathIndex() const noexcept
    {
        return pathIndex;
    }

    bool NavAgent::hasPath() const noexcept
    {
        return pathIndex < path.size();
    }

    bool NavAgent::hasReachedTarget() const noexcept
    {
        return reachedTarget;
    }

    bool NavAgent::hasArrived() const noexcept
    {
        return hasReachedTarget();
    }

    std::uint32_t NavAgent::getGraphVersion() const noexcept
    {
        return graphVersion;
    }

    StateMachine& NavAgent::getStateMachine() noexcept
    {
        return stateMachine;
    }

    const StateMachine& NavAgent::getStateMachine() const noexcept
    {
        return stateMachine;
    }

    bool NavAgent::needsReplan(Vector2 destination, const NavGraph& graph) const noexcept
    {
        if (!plannedDestinationIsSet || graphVersion != graph.getVersion())
            return true;
        return graph.getNearestNode(destination) != graph.getNearestNode(plannedDestination);
    }

    bool NavAgent::hasPlannedDestination() const noexcept
    {
        return plannedDestinationIsSet;
    }

    Vector2 NavAgent::getPlannedDestination() const noexcept
    {
        return plannedDestination;
    }

    void NavAgent::clearRoute() noexcept
    {
        path.clear();
        pathIndex = 0;
        graphVersion = std::numeric_limits<std::uint32_t>::max();
        plannedDestination = {};
        plannedDestinationIsSet = false;
        reachedTarget = false;
        velocity = {};
    }

    void NavAgent::stop() noexcept
    {
        clearRoute();
        velocity = {};
    }

    void NavAgent::setPatrolIndex(std::size_t index) noexcept
    {
        if (patrolPoints.empty())
        {
            patrolIndex = 0;
            return;
        }
        patrolIndex = index % patrolPoints.size();
    }

    void NavAgent::moveAlongPath(float deltaTime, const NavGraph& graph)
    {
        const Vector2 startPosition = position;
        double remainingDistance = static_cast<double>(speed) * deltaTime;
        while (pathIndex < path.size() && remainingDistance > 0.0)
        {
            const auto waypoint = graph.getNodePosition(path[pathIndex]);
            if (!waypoint.has_value() || !graph.isNodeAvailable(path[pathIndex]))
            {
                clearRoute();
                return;
            }

            const double distance = distanceBetween(position, *waypoint);
            if (distance <= arriveDistance)
            {
                ++pathIndex;
                continue;
            }

            const double travelDistance = std::min(distance, remainingDistance);
            const double ratio = travelDistance / distance;
            position.x += static_cast<float>((waypoint->x - position.x) * ratio);
            position.y += static_cast<float>((waypoint->y - position.y) * ratio);
            remainingDistance -= travelDistance;
            if (travelDistance >= distance)
                ++pathIndex;
        }

        reachedTarget = !path.empty() && plannedDestinationIsSet && pathIndex >= path.size();
        if (deltaTime > 0.0F)
        {
            velocity.x = (position.x - startPosition.x) / deltaTime;
            velocity.y = (position.y - startPosition.y) / deltaTime;
        }
    }

    void NavAgent::validateDescription(const AgentDesc& description)
    {
        if (!isFinite(description.position) || !std::isfinite(description.speed) || description.speed < 0.0F ||
            !std::isfinite(description.arriveDistance) || description.arriveDistance < 0.0F)
        {
            throw std::invalid_argument("NavAgent: ongeldige positie, speed of arriveDistance");
        }
        if (description.hasTarget && !isFinite(description.target))
            throw std::invalid_argument("NavAgent: target moet eindig zijn");
        if (!std::all_of(description.patrolPoints.begin(), description.patrolPoints.end(), isFinite))
            throw std::invalid_argument("NavAgent: patrolPoints moeten eindig zijn");
    }
} // namespace engine::subsystems
