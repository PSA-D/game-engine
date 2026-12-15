#include "subsystems/ai/NavAgent.h"

#include "subsystems/ai/AStarPathFinder.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <vector>

namespace engine::subsystems
{
    namespace
    {
        using Catch::Matchers::WithinAbs;

        NavGraph makeLineGraph(std::uint32_t count)
        {
            NavGraph graph;
            for (std::uint32_t id = 0; id < count; ++id)
                static_cast<void>(graph.addNode({static_cast<float>(id), 0.0F}));
            for (std::uint32_t id = 1; id < count; ++id)
                static_cast<void>(graph.addEdge(id - 1, id, 1.0F, true));
            return graph;
        }

        AgentDesc makeAgent(Vector2 position, AgentBehavior behavior, Vector2 target = {})
        {
            AgentDesc description;
            description.position = position;
            description.behavior = behavior;
            description.target = target;
            description.hasTarget = behavior == AgentBehavior::Chase || behavior == AgentBehavior::Flee;
            description.speed = 1.0F;
            description.arriveDistance = 0.01F;
            return description;
        }
    } // namespace

    TEST_CASE("A new NavAgent starts idle without a target", "[ai][navagent]")
    {
        NavAgent agent;

        CHECK(agent.getBehavior() == AgentBehavior::Idle);
        CHECK_FALSE(agent.hasTarget());
        CHECK_FALSE(agent.hasPath());
        CHECK_FALSE(agent.isInUse());
    }

    TEST_CASE("Idle agents do not move and keep zero velocity", "[ai][navagent]")
    {
        NavGraph graph = makeLineGraph(3);
        AStarPathFinder pathFinder;
        NavAgent agent{makeAgent({0.0F, 0.0F}, AgentBehavior::Idle)};
        agent.setTargetPosition({2.0F, 0.0F});
        agent.setInUse(true);

        agent.update(1.0F, graph, pathFinder);

        CHECK(agent.getPosition() == Vector2{0.0F, 0.0F});
        CHECK(agent.getVelocity() == Vector2{});
        CHECK_FALSE(agent.hasPath());
    }

    TEST_CASE("StateMachine applies matching behavior transition rules", "[ai][navagent]")
    {
        NavGraph graph = makeLineGraph(2);
        AStarPathFinder pathFinder;
        NavAgent agent{makeAgent({0.0F, 0.0F}, AgentBehavior::Idle)};
        agent.getStateMachine().addRule({AgentBehavior::Idle,
                                         AgentBehavior::Chase,
                                         [](const NavAgent& candidate) { return candidate.hasTarget(); }});
        agent.setTargetPosition({1.0F, 0.0F});
        agent.setInUse(true);

        agent.update(0.5F, graph, pathFinder);

        CHECK(agent.getBehavior() == AgentBehavior::Chase);
        CHECK(agent.getStateMachine().getTimeInState() == 0.0F);
        CHECK_THAT(agent.getPosition().x, WithinAbs(0.5, 1.0e-5));

        agent.update(0.25F, graph, pathFinder);
        CHECK_THAT(agent.getStateMachine().getTimeInState(), WithinAbs(0.25, 1.0e-5));
    }

    TEST_CASE("Patrol visits points in order and loops back to the first", "[ai][navagent]")
    {
        NavGraph graph = makeLineGraph(3);
        AStarPathFinder pathFinder;
        AgentDesc description = makeAgent({0.0F, 0.0F}, AgentBehavior::Patrol);
        description.patrolPoints = {{1.0F, 0.0F}, {2.0F, 0.0F}};
        NavAgent agent{description};
        agent.setInUse(true);

        agent.update(0.5F, graph, pathFinder);
        CHECK(agent.getPatrolIndex() == 0);
        CHECK_THAT(agent.getPosition().x, WithinAbs(0.5, 1.0e-5));

        agent.update(0.5F, graph, pathFinder);
        CHECK(agent.hasReachedTarget());
        CHECK(agent.getPatrolIndex() == 0);
        CHECK_THAT(agent.getPosition().x, WithinAbs(1.0, 1.0e-5));

        agent.update(0.25F, graph, pathFinder);
        CHECK(agent.getPatrolIndex() == 1);
        CHECK_THAT(agent.getPosition().x, WithinAbs(1.25, 1.0e-5));

        agent.update(0.75F, graph, pathFinder);
        CHECK(agent.hasReachedTarget());
        CHECK_THAT(agent.getPosition().x, WithinAbs(2.0, 1.0e-5));

        agent.update(0.25F, graph, pathFinder);
        CHECK(agent.getPatrolIndex() == 0);
        CHECK_THAT(agent.getPosition().x, WithinAbs(1.75, 1.0e-5));
    }

    TEST_CASE("Chase follows a path and replans when the target moves", "[ai][navagent]")
    {
        NavGraph graph = makeLineGraph(4);
        AStarPathFinder pathFinder;
        NavAgent agent{makeAgent({0.0F, 0.0F}, AgentBehavior::Chase, {2.0F, 0.0F})};
        agent.setInUse(true);

        agent.update(0.5F, graph, pathFinder);
        CHECK_THAT(agent.getPosition().x, WithinAbs(0.5, 1.0e-5));
        CHECK(agent.getPlannedDestination() == Vector2{2.0F, 0.0F});

        agent.setTargetPosition({3.0F, 0.0F});
        agent.update(0.0F, graph, pathFinder);

        CHECK(agent.getPlannedDestination() == Vector2{3.0F, 0.0F});
        CHECK(agent.getGraphVersion() == graph.getVersion());
        CHECK_THAT(agent.getPosition().x, WithinAbs(0.5, 1.0e-5));
        CHECK(agent.getVelocity() == Vector2{});
    }

    TEST_CASE("Chase keeps its route for target motion within one node and avoids backing up on replan",
              "[ai][navagent]")
    {
        NavGraph graph = makeLineGraph(4);
        AStarPathFinder pathFinder;
        NavAgent agent{makeAgent({0.0F, 0.0F}, AgentBehavior::Chase, {3.0F, 0.0F})};
        agent.setInUse(true);

        agent.update(0.5F, graph, pathFinder);
        CHECK_THAT(agent.getPosition().x, WithinAbs(0.5, 1.0e-5));

        agent.setTargetPosition({2.2F, 0.0F});
        agent.update(0.0F, graph, pathFinder);
        CHECK(agent.getPlannedDestination() == Vector2{2.2F, 0.0F});
        CHECK_THAT(agent.getPosition().x, WithinAbs(0.5, 1.0e-5));

        agent.update(0.25F, graph, pathFinder);
        CHECK_THAT(agent.getPosition().x, WithinAbs(0.75, 1.0e-5));

        agent.setTargetPosition({2.4F, 0.0F});
        agent.update(0.0F, graph, pathFinder);
        CHECK(agent.getPlannedDestination() == Vector2{2.2F, 0.0F});
    }

    TEST_CASE("Chase replans when an obstacle changes the graph", "[ai][navagent]")
    {
        NavGraph graph;
        const auto start = graph.addNode({0.0F, 0.0F});
        const auto blockedRoute = graph.addNode({1.0F, 0.0F});
        const auto goal = graph.addNode({2.0F, 0.0F});
        const auto detour = graph.addNode({1.0F, 1.0F});
        REQUIRE(graph.addEdge(start, blockedRoute, 1.0F, true));
        REQUIRE(graph.addEdge(blockedRoute, goal, 1.0F, true));
        REQUIRE(graph.addEdge(start, detour, 2.0F, true));
        REQUIRE(graph.addEdge(detour, goal, 2.0F, true));
        AStarPathFinder pathFinder;
        NavAgent agent{makeAgent({0.0F, 0.0F}, AgentBehavior::Chase, {2.0F, 0.0F})};
        agent.setInUse(true);

        agent.update(0.0F, graph, pathFinder);
        REQUIRE(agent.getPath() == std::vector<std::uint32_t>{start, blockedRoute, goal});

        static_cast<void>(graph.addObstacle({1.0F, 0.0F}, ObstacleShape::Circle, 0.1F));
        agent.update(0.0F, graph, pathFinder);

        CHECK(agent.getGraphVersion() == graph.getVersion());
        CHECK(agent.getPath() == std::vector<std::uint32_t>{start, detour, goal});
    }

    TEST_CASE("Flee chooses and follows the farthest reachable node from its target", "[ai][navagent]")
    {
        NavGraph graph = makeLineGraph(4);
        AStarPathFinder pathFinder;
        NavAgent agent{makeAgent({1.0F, 0.0F}, AgentBehavior::Flee, {0.0F, 0.0F})};
        agent.setInUse(true);

        agent.update(1.0F, graph, pathFinder);
        CHECK(agent.getPlannedDestination() == Vector2{3.0F, 0.0F});
        CHECK_THAT(agent.getPosition().x, WithinAbs(2.0, 1.0e-5));

        agent.update(1.0F, graph, pathFinder);
        CHECK(agent.hasReachedTarget());
        CHECK_THAT(agent.getPosition().x, WithinAbs(3.0, 1.0e-5));

        agent.update(0.25F, graph, pathFinder);
        CHECK(agent.getVelocity() == Vector2{});
        CHECK_THAT(agent.getPosition().x, WithinAbs(3.0, 1.0e-5));
    }

    TEST_CASE("NavAgent ignores updates until it is in use and bumps generation on reuse", "[ai][navagent]")
    {
        NavGraph graph = makeLineGraph(2);
        AStarPathFinder pathFinder;
        NavAgent agent{makeAgent({0.0F, 0.0F}, AgentBehavior::Chase, {1.0F, 0.0F})};

        agent.update(1.0F, graph, pathFinder);
        CHECK(agent.getPosition() == Vector2{0.0F, 0.0F});
        CHECK_FALSE(agent.hasPath());

        agent.setInUse(true);
        const auto firstGeneration = agent.getGeneration();
        agent.update(1.0F, graph, pathFinder);
        CHECK(agent.getPosition() == Vector2{1.0F, 0.0F});

        agent.setInUse(false);
        agent.setPosition({0.0F, 0.0F});
        agent.setInUse(true);
        CHECK(agent.getGeneration() > firstGeneration);
    }

    TEST_CASE("NavAgent handles empty patrols, unreachable paths, and zero delta", "[ai][navagent]")
    {
        NavGraph graph;
        const auto start = graph.addNode({0.0F, 0.0F});
        const auto goal = graph.addNode({2.0F, 0.0F});
        AStarPathFinder pathFinder;

        SECTION("An empty patrol stays still")
        {
            NavAgent agent{makeAgent({0.0F, 0.0F}, AgentBehavior::Patrol)};
            agent.setInUse(true);
            agent.update(1.0F, graph, pathFinder);
            CHECK(agent.getPosition() == Vector2{});
            CHECK(agent.getVelocity() == Vector2{});
        }

        SECTION("An unreachable chase target stays still until the graph changes")
        {
            NavAgent agent{makeAgent({0.0F, 0.0F}, AgentBehavior::Chase, {2.0F, 0.0F})};
            agent.setInUse(true);
            agent.update(1.0F, graph, pathFinder);
            CHECK_FALSE(agent.hasPath());
            CHECK_FALSE(agent.hasReachedTarget());
            CHECK(agent.getPosition() == Vector2{});

            REQUIRE(graph.addEdge(start, goal, 1.0F, true));
            agent.update(0.0F, graph, pathFinder);
            CHECK(agent.hasPath());
            CHECK(agent.getPosition() == Vector2{});
            CHECK(agent.getVelocity() == Vector2{});
        }

        SECTION("A zero delta can replan but cannot move the agent")
        {
            REQUIRE(graph.addEdge(start, goal, 1.0F, true));
            NavAgent agent{makeAgent({0.0F, 0.0F}, AgentBehavior::Chase, {2.0F, 0.0F})};
            agent.setInUse(true);

            agent.update(0.0F, graph, pathFinder);

            CHECK(agent.hasPath());
            CHECK(agent.getPosition() == Vector2{});
            CHECK(agent.getVelocity() == Vector2{});
        }
    }
} // namespace engine::subsystems
