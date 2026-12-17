#include "subsystems/ai/AISubsystem.h"

#include "runtime/GameObject.h"
#include "runtime/Level.h"
#include "runtime/Region.h"
#include "runtime/Scene.h"
#include "subsystems/ai/AiAgent.h"
#include "subsystems/ai/FollowTarget.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

namespace engine::subsystems
{
    namespace
    {
        using Catch::Matchers::WithinAbs;

        void addLine(NavGraph& graph, std::uint32_t count)
        {
            for (std::uint32_t id = 0; id < count; ++id)
                static_cast<void>(graph.addNode({static_cast<float>(id), 0.0F}));
            for (std::uint32_t id = 1; id < count; ++id)
                REQUIRE(graph.addEdge(id - 1, id, 1.0F, true));
        }

        void activateScene(engine::Scene& scene)
        {
            engine::Level& level = scene.createLevel("level");
            engine::Region& region = level.createRegion("region");
            REQUIRE(scene.activateLevel(level));
            REQUIRE(level.activateRegion(region));
        }
    } // namespace

    TEST_CASE("AISubsystem creates, destroys and reuses generation-checked agent handles", "[ai][aisubsystem]")
    {
        AISubsystem ai;
        const AgentHandle first = ai.createAgent();

        REQUIRE(first.isValid());
        CHECK(ai.getAgentBehavior(first) == AgentBehavior::Idle);
        const auto initialState = ai.getAgentState(first);
        REQUIRE(initialState.has_value());
        CHECK(initialState->position == Vector2{});
        CHECK(initialState->velocity == Vector2{});
        CHECK_FALSE(initialState->hasPath);
        CHECK_FALSE(initialState->reachedTarget);

        CHECK_FALSE(ai.getAgentState({}).has_value());
        CHECK_FALSE(ai.destroyAgent({}));
        REQUIRE(ai.destroyAgent(first));
        CHECK_FALSE(ai.getAgentState(first).has_value());
        CHECK_FALSE(ai.destroyAgent(first));

        const AgentHandle reused = ai.createAgent();
        CHECK(reused.id == first.id);
        CHECK(reused.generation != first.generation);
        CHECK_FALSE(ai.setAgentSpeed(first, 2.0F));
        CHECK(ai.getAgentState(reused).has_value());
    }

    TEST_CASE("AISubsystem exposes only the remaining planned path", "[ai][aisubsystem]")
    {
        AISubsystem ai;
        addLine(ai.getNavGraph(), 4);
        AgentDesc description;
        description.behavior = AgentBehavior::Chase;
        description.hasTarget = true;
        description.target = {3.0F, 0.0F};
        const auto agent = ai.createAgent(description);
        engine::Scene scene{1, "Path snapshot"};

        REQUIRE(ai.getAgentPath(agent).has_value());
        CHECK(ai.getAgentPath(agent)->empty());
        CHECK_FALSE(ai.getAgentPath({}).has_value());
        ai.update(0.5F, scene);
        REQUIRE(ai.getAgentPath(agent).has_value());
        CHECK(*ai.getAgentPath(agent) == std::vector<std::uint32_t>{1, 2, 3});
        ai.update(1.0F, scene);
        CHECK(*ai.getAgentPath(agent) == std::vector<std::uint32_t>{2, 3});
        ai.update(2.0F, scene);
        CHECK(ai.getAgentPath(agent)->empty());
        REQUIRE(ai.destroyAgent(agent));
        CHECK_FALSE(ai.getAgentPath(agent).has_value());
    }

    TEST_CASE("AISubsystem setters configure agents and state transitions", "[ai][aisubsystem]")
    {
        AISubsystem ai;
        addLine(ai.getNavGraph(), 3);
        const AgentHandle agent = ai.createAgent();

        REQUIRE(ai.setAgentPosition(agent, {0.0F, 0.0F}));
        REQUIRE(ai.setAgentSpeed(agent, 2.0F));
        REQUIRE(ai.setAgentArriveDistance(agent, 0.01F));
        REQUIRE(ai.setAgentTargetPosition(agent, {2.0F, 0.0F}));
        REQUIRE(ai.setAgentBehavior(agent, AgentBehavior::Chase));

        engine::Scene scene{1, "AI setters"};
        ai.update(0.25F, scene);
        auto state = ai.getAgentState(agent);
        REQUIRE(state.has_value());
        CHECK_THAT(state->position.x, WithinAbs(0.5, 1.0e-5));
        CHECK_THAT(state->velocity.x, WithinAbs(2.0, 1.0e-5));
        CHECK(state->hasPath);
        CHECK_FALSE(state->reachedTarget);

        REQUIRE(ai.setAgentPosition(agent, {0.0F, 0.0F}));
        REQUIRE(ai.setAgentBehavior(agent, AgentBehavior::Idle));
        REQUIRE(ai.setAgentPatrolPoints(agent, {{1.0F, 0.0F}}));
        REQUIRE(ai.setAgentBehavior(agent, AgentBehavior::Patrol));
        ai.update(0.5F, scene);
        state = ai.getAgentState(agent);
        REQUIRE(state.has_value());
        CHECK_THAT(state->position.x, WithinAbs(1.0, 1.0e-5));
        CHECK(state->reachedTarget);

        REQUIRE(ai.setAgentBehavior(agent, AgentBehavior::Idle));
        REQUIRE(ai.setAgentTargetPosition(agent, {2.0F, 0.0F}));
        REQUIRE(ai.setAgentRules(agent,
                                 {{AgentBehavior::Idle,
                                   AgentBehavior::Chase,
                                   [](const NavAgent& candidate) { return candidate.hasTarget(); }}}));
        ai.update(0.0F, scene);
        CHECK(ai.getAgentBehavior(agent) == AgentBehavior::Chase);

        REQUIRE(ai.clearAgentTarget(agent));
        ai.update(0.0F, scene);
        state = ai.getAgentState(agent);
        REQUIRE(state.has_value());
        CHECK_FALSE(state->hasPath);
    }

    TEST_CASE("AISubsystem updates all in-use agents and handles obstacle movement", "[ai][aisubsystem]")
    {
        AISubsystem ai;
        addLine(ai.getNavGraph(), 4);
        const AgentHandle first = ai.createAgent();
        AgentDesc secondDescription;
        secondDescription.position = {1.0F, 0.0F};
        secondDescription.behavior = AgentBehavior::Chase;
        secondDescription.target = {3.0F, 0.0F};
        secondDescription.hasTarget = true;
        const AgentHandle second = ai.createAgent(secondDescription);
        REQUIRE(ai.setAgentBehavior(first, AgentBehavior::Chase));
        REQUIRE(ai.setAgentTargetPosition(first, {3.0F, 0.0F}));
        REQUIRE(ai.setAgentSpeed(first, 2.0F));
        REQUIRE(ai.setAgentSpeed(second, 1.0F));

        engine::Scene scene{2, "multiple agents"};
        ai.update(0.5F, scene);

        const auto firstState = ai.getAgentState(first);
        const auto secondState = ai.getAgentState(second);
        REQUIRE(firstState.has_value());
        REQUIRE(secondState.has_value());
        CHECK_THAT(firstState->position.x, WithinAbs(1.0, 1.0e-5));
        CHECK_THAT(secondState->position.x, WithinAbs(1.5, 1.0e-5));

        const auto obstacle = ai.addObstacle({1.0F, 0.0F}, ObstacleShape::Circle, 0.25F);
        CHECK_FALSE(ai.getNavGraph().isWalkable(1));
        REQUIRE(ai.moveObstacle(obstacle, {2.0F, 0.0F}));
        CHECK(ai.getNavGraph().isWalkable(1));
        CHECK_FALSE(ai.getNavGraph().isWalkable(2));
        CHECK_FALSE(ai.moveObstacle({}, {0.0F, 0.0F}));
        REQUIRE(ai.removeObstacle(obstacle));
        CHECK(ai.getNavGraph().isWalkable(2));
    }

    TEST_CASE("AISubsystem replans a route after an obstacle is added", "[ai][aisubsystem]")
    {
        AISubsystem ai;
        NavGraph& graph = ai.getNavGraph();
        const auto start = graph.addNode({0.0F, 0.0F});
        const auto blockedRoute = graph.addNode({1.0F, 0.0F});
        const auto goal = graph.addNode({2.0F, 0.0F});
        const auto detour = graph.addNode({1.0F, 1.0F});
        REQUIRE(graph.addEdge(start, blockedRoute, 1.0F, true));
        REQUIRE(graph.addEdge(blockedRoute, goal, 1.0F, true));
        REQUIRE(graph.addEdge(start, detour, 2.0F, true));
        REQUIRE(graph.addEdge(detour, goal, 2.0F, true));

        AgentDesc description;
        description.behavior = AgentBehavior::Chase;
        description.target = {2.0F, 0.0F};
        description.hasTarget = true;
        const AgentHandle agent = ai.createAgent(description);
        engine::Scene scene{4, "replan around obstacle"};
        ai.update(0.0F, scene);
        REQUIRE(ai.getAgentState(agent)->hasPath);

        static_cast<void>(ai.addObstacle({1.0F, 0.0F}, ObstacleShape::Circle, 0.1F));
        ai.update(0.0F, scene);
        REQUIRE(ai.getAgentState(agent)->hasPath);
        ai.update(1.5F, scene);

        const auto state = ai.getAgentState(agent);
        REQUIRE(state.has_value());
        CHECK(state->position.y > 0.9F);
    }

    TEST_CASE("FollowTarget feeds the target position to its agent and syncs owner transform", "[ai][followtarget]")
    {
        AISubsystem ai;
        NavGraph& graph = ai.getNavGraph();
        for (std::uint32_t id = 0; id < 3; ++id)
            static_cast<void>(graph.addNode({10.0F + static_cast<float>(id), 0.0F}));
        REQUIRE(graph.addEdge(0, 1, 1.0F, true));
        REQUIRE(graph.addEdge(1, 2, 1.0F, true));

        engine::Scene scene{3, "follow target"};
        activateScene(scene);
        engine::GameObject& parent = scene.createGameObject("parent");
        engine::GameObject& follower = scene.createGameObject("follower");
        engine::GameObject& fleer = scene.createGameObject("fleer");
        engine::GameObject& target = scene.createGameObject("target");
        parent.getTransform().setLocalPosition({10.0F, 0.0F});
        REQUIRE(follower.setParent(&parent, false));
        target.getTransform().setLocalPosition({12.0F, 0.0F});

        AgentDesc description;
        description.position = {10.0F, 0.0F};
        description.speed = 1.0F;
        const AgentHandle agent = ai.createAgent(description);
        follower.addComponent<AiAgent>(agent);
        follower.addComponent<FollowTarget>(target);

        AgentDesc fleeDescription;
        fleeDescription.position = {12.0F, 0.0F};
        fleeDescription.behavior = AgentBehavior::Flee;
        const AgentHandle fleeAgent = ai.createAgent(fleeDescription);
        fleer.addComponent<AiAgent>(fleeAgent);
        fleer.addComponent<FollowTarget>(target);

        ai.update(2.0F, scene);

        const auto state = ai.getAgentState(agent);
        REQUIRE(state.has_value());
        CHECK(ai.getAgentBehavior(agent) == AgentBehavior::Chase);
        CHECK(state->reachedTarget);
        CHECK_THAT(state->position.x, WithinAbs(12.0, 1.0e-5));
        CHECK_THAT(follower.getTransform().getLocalPosition().x, WithinAbs(2.0, 1.0e-5));
        CHECK_THAT(follower.getTransform().getWorldPosition().x, WithinAbs(12.0, 1.0e-5));
        CHECK(ai.getAgentBehavior(fleeAgent) == AgentBehavior::Flee);
        CHECK_THAT(ai.getAgentState(fleeAgent)->position.x, WithinAbs(10.0, 1.0e-5));

        target.getTransform().setLocalPosition({11.0F, 0.0F});
        ai.update(1.0F, scene);
        CHECK_THAT(follower.getTransform().getWorldPosition().x, WithinAbs(11.0, 1.0e-5));

        target.destroy();
        ai.update(0.5F, scene);
        CHECK_FALSE(ai.getAgentState(agent)->hasPath);
    }
} // namespace engine::subsystems
