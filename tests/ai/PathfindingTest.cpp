#include "subsystems/ai/AStarPathFinder.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace engine::subsystems
{
    TEST_CASE("AStarPathFinder finds a simple route", "[ai][pathfinding]")
    {
        NavGraph graph;
        const auto start = graph.addNode({0.0F, 0.0F});
        const auto middle = graph.addNode({1.0F, 0.0F});
        const auto goal = graph.addNode({2.0F, 0.0F});
        REQUIRE(graph.addEdge(start, middle, 1.0F));
        REQUIRE(graph.addEdge(middle, goal, 1.0F));

        const auto result = AStarPathFinder{}.findPath(graph, {0.0F, 0.0F}, {2.0F, 0.0F});

        REQUIRE(result.has_value());
        CHECK(result->path == std::vector<std::uint32_t>{start, middle, goal});
        CHECK(result->totalCost == 2.0F);
    }

    TEST_CASE("AStarPathFinder selects the lowest-cost route", "[ai][pathfinding]")
    {
        NavGraph graph;
        const auto start = graph.addNode({0.0F, 0.0F});
        const auto detour = graph.addNode({1.0F, 1.0F});
        const auto goal = graph.addNode({2.0F, 0.0F});
        REQUIRE(graph.addEdge(start, goal, 8.0F));
        REQUIRE(graph.addEdge(start, detour, 2.0F));
        REQUIRE(graph.addEdge(detour, goal, 2.0F));

        const auto result = AStarPathFinder{}.findPath(graph, {0.0F, 0.0F}, {2.0F, 0.0F});

        REQUIRE(result.has_value());
        CHECK(result->path == std::vector<std::uint32_t>{start, detour, goal});
        CHECK(result->totalCost == 4.0F);
    }

    TEST_CASE("AStarPathFinder uses weighted edge costs rather than geometric distance", "[ai][pathfinding]")
    {
        NavGraph graph;
        const auto start = graph.addNode({0.0F, 0.0F});
        const auto near = graph.addNode({1.0F, 0.0F});
        const auto far = graph.addNode({0.0F, 5.0F});
        const auto goal = graph.addNode({2.0F, 0.0F});
        REQUIRE(graph.addEdge(start, near, 50.0F));
        REQUIRE(graph.addEdge(near, goal, 50.0F));
        REQUIRE(graph.addEdge(start, far, 0.25F));
        REQUIRE(graph.addEdge(far, goal, 0.25F));

        const auto result = AStarPathFinder{}.findPath(graph, {0.0F, 0.0F}, {2.0F, 0.0F});

        REQUIRE(result.has_value());
        CHECK(result->path == std::vector<std::uint32_t>{start, far, goal});
        CHECK(result->totalCost == 0.5F);
    }

    TEST_CASE("AStarPathFinder returns a one-node route when start and goal resolve to the same node",
              "[ai][pathfinding]")
    {
        NavGraph graph;
        const auto only = graph.addNode({3.0F, 4.0F});

        const auto result = AStarPathFinder{}.findPath(graph, {3.0F, 4.0F}, {3.0F, 4.0F});

        REQUIRE(result.has_value());
        CHECK(result->path == std::vector<std::uint32_t>{only});
        CHECK(result->totalCost == 0.0F);
    }

    TEST_CASE("AStarPathFinder returns no route for an unreachable goal", "[ai][pathfinding]")
    {
        NavGraph graph;
        static_cast<void>(graph.addNode({0.0F, 0.0F}));
        static_cast<void>(graph.addNode({1.0F, 0.0F}));

        CHECK_FALSE(AStarPathFinder{}.findPath(graph, {0.0F, 0.0F}, {1.0F, 0.0F}).has_value());
    }

    TEST_CASE("NavGraph safely rejects invalid node ids", "[ai][pathfinding]")
    {
        NavGraph graph;
        const auto valid = graph.addNode({0.0F, 0.0F});

        CHECK_FALSE(graph.addEdge(valid, NavGraph::invalidNodeId, 1.0F));
        CHECK_FALSE(graph.getNodePosition(NavGraph::invalidNodeId).has_value());
        CHECK(graph.getNeighbors(NavGraph::invalidNodeId).empty());
        CHECK_FALSE(graph.isNodeAvailable(NavGraph::invalidNodeId));
        CHECK_FALSE(graph.setNodeDisabled(NavGraph::invalidNodeId, true));
        NavGraph emptyGraph;
        CHECK_FALSE(AStarPathFinder{}.findPath(emptyGraph, {0.0F, 0.0F}, {5.0F, 5.0F}).has_value());
    }

    TEST_CASE("AStarPathFinder handles cycles without revisiting settled routes", "[ai][pathfinding]")
    {
        NavGraph graph;
        const auto start = graph.addNode({0.0F, 0.0F});
        const auto first = graph.addNode({1.0F, 0.0F});
        const auto second = graph.addNode({1.0F, 1.0F});
        const auto goal = graph.addNode({2.0F, 0.0F});
        REQUIRE(graph.addEdge(start, first, 1.0F));
        REQUIRE(graph.addEdge(first, second, 1.0F));
        REQUIRE(graph.addEdge(second, first, 1.0F));
        REQUIRE(graph.addEdge(second, goal, 1.0F));

        const auto result = AStarPathFinder{}.findPath(graph, {0.0F, 0.0F}, {2.0F, 0.0F});

        REQUIRE(result.has_value());
        CHECK(result->path == std::vector<std::uint32_t>{start, first, second, goal});
        CHECK(result->totalCost == 3.0F);
    }

    TEST_CASE("NavGraph rejects non-finite edge costs", "[ai][pathfinding]")
    {
        NavGraph graph;
        const auto start = graph.addNode({0.0F, 0.0F});
        const auto goal = graph.addNode({1.0F, 0.0F});

        CHECK_THROWS_AS(graph.addEdge(start, goal, -1.0F), std::invalid_argument);
        CHECK_THROWS_AS(graph.addEdge(start, goal, std::numeric_limits<float>::infinity()), std::invalid_argument);
        CHECK(graph.getNeighbors(start).empty());
    }
} // namespace engine::subsystems
