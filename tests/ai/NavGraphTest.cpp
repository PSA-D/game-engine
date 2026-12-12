#include "subsystems/ai/NavGraph.h"

#include <catch2/catch_test_macros.hpp>

#include <limits>
#include <stdexcept>
#include <vector>

namespace engine::subsystems
{
    TEST_CASE("NavGraph adds nodes and directed or bidirectional edges", "[ai][navgraph]")
    {
        NavGraph graph;
        const auto first = graph.addNode({0.0F, 0.0F});
        const auto second = graph.addNode({1.0F, 0.0F});
        const auto third = graph.addNode({2.0F, 0.0F});

        REQUIRE(graph.addEdge(first, second, 1.5F));
        REQUIRE(graph.addEdge(second, third, 2.0F, true));

        CHECK(graph.getNodeCount() == 3);
        CHECK(graph.getNodePosition(first) == Vector2{0.0F, 0.0F});
        CHECK(graph.getNeighbors(first) == std::vector<NavEdge>{{second, 1.5F}});
        CHECK(graph.getNeighbors(second) == std::vector<NavEdge>{{third, 2.0F}});
        CHECK(graph.getNeighbors(third) == std::vector<NavEdge>{{second, 2.0F}});
    }

    TEST_CASE("NavGraph rejects invalid ids and respects disabled nodes", "[ai][navgraph]")
    {
        NavGraph graph;
        const auto first = graph.addNode({0.0F, 0.0F});
        const auto second = graph.addNode({2.0F, 0.0F});

        CHECK_FALSE(graph.addEdge(first, NavGraph::invalidNodeId, 1.0F));
        CHECK_FALSE(graph.getNodePosition(NavGraph::invalidNodeId).has_value());
        CHECK(graph.getNeighbors(NavGraph::invalidNodeId).empty());
        CHECK_FALSE(graph.isNodeAvailable(NavGraph::invalidNodeId));
        CHECK_FALSE(graph.setNodeDisabled(NavGraph::invalidNodeId, true));
        CHECK(graph.getNearestNode({1.9F, 0.0F}) == second);
        REQUIRE(graph.setNodeDisabled(second, true));
        CHECK_FALSE(graph.isNodeAvailable(second));
        CHECK(graph.getNearestNode({1.9F, 0.0F}) == first);
        CHECK_FALSE(graph.getNearestNode({5.0F, 0.0F}, 1.0F).has_value());
        CHECK(graph.setNodeDisabled(second, false));
        CHECK(graph.isNodeAvailable(second));
    }

    TEST_CASE("NavGraph radius queries return only available nodes", "[ai][navgraph]")
    {
        NavGraph graph;
        const auto first = graph.addNode({0.0F, 0.0F});
        const auto second = graph.addNode({1.0F, 0.0F});
        const auto third = graph.addNode({2.0F, 0.0F});
        REQUIRE(graph.setNodeDisabled(second, true));

        CHECK(graph.getNodesInRadius({0.0F, 0.0F}, 1.0F) == std::vector<std::uint32_t>{first});
        CHECK(graph.getNodesInRadius({1.0F, 0.0F}, 1.0F) == std::vector<std::uint32_t>{first, third});
        CHECK(graph.getNodesInRadius({0.0F, 0.0F}, -1.0F).empty());
    }

    TEST_CASE("NavGraph blocks nodes covered by a circle or box obstacle", "[ai][navgraph]")
    {
        NavGraph graph;
        const auto circleNode = graph.addNode({0.0F, 0.0F});
        const auto boxNode = graph.addNode({4.0F, 0.0F});
        const auto safeNode = graph.addNode({8.0F, 0.0F});

        const auto circle = graph.addObstacle({0.0F, 0.0F}, ObstacleShape::Circle, 1.0F);
        const auto box = graph.addObstacle({4.0F, 0.0F}, ObstacleShape::Box, 0.0F, {2.0F, 2.0F});

        CHECK(graph.isNodeBlocked(circleNode));
        CHECK(graph.isNodeBlocked(boxNode));
        CHECK(graph.isNodeAvailable(safeNode));
        CHECK(graph.getNearestNode({0.0F, 0.0F}) == safeNode);
        CHECK(graph.getObstacle(circle).has_value());
        CHECK(graph.getObstacle(box).has_value());
    }

    TEST_CASE("NavGraph blocks nodes inside polygon obstacles", "[ai][navgraph]")
    {
        NavGraph graph;
        const auto inside = graph.addNode({0.0F, 0.0F});
        const auto outside = graph.addNode({2.0F, 0.0F});
        const auto polygon = graph.addObstacle(
            {0.0F, 0.0F},
            ObstacleShape::Polygon,
            0.0F,
            {},
            {{-1.0F, -1.0F}, {1.0F, -1.0F}, {0.0F, 1.0F}});

        CHECK(graph.isNodeBlocked(inside));
        CHECK(graph.isNodeAvailable(outside));
        CHECK(graph.getObstacle(polygon)->vertices.size() == 3);
    }

    TEST_CASE("Removing one overlapping obstacle leaves shared nodes blocked", "[ai][navgraph]")
    {
        NavGraph graph;
        const auto covered = graph.addNode({0.0F, 0.0F});
        const auto first = graph.addObstacle({0.0F, 0.0F}, ObstacleShape::Circle, 2.0F);
        const auto second = graph.addObstacle({1.0F, 0.0F}, ObstacleShape::Circle, 2.0F);

        REQUIRE(graph.isNodeBlocked(covered));
        REQUIRE(graph.removeObstacle(first));
        CHECK(graph.isNodeBlocked(covered));
        CHECK_FALSE(graph.removeObstacle(first));
        REQUIRE(graph.removeObstacle(second));
        CHECK_FALSE(graph.isNodeBlocked(covered));
    }

    TEST_CASE("NavGraph recomputes blocked state from every active obstacle", "[ai][navgraph]")
    {
        NavGraph graph;
        const auto first = graph.addNode({0.0F, 0.0F});
        const auto second = graph.addNode({3.0F, 0.0F});
        const auto third = graph.addNode({7.0F, 0.0F});
        const auto circle = graph.addObstacle({0.0F, 0.0F}, ObstacleShape::Circle, 0.5F);
        const auto box = graph.addObstacle({3.0F, 0.0F}, ObstacleShape::Box, 0.0F, {1.0F, 1.0F});

        const std::vector<bool> incremental{
            graph.isNodeBlocked(first), graph.isNodeBlocked(second), graph.isNodeBlocked(third)};
        const auto version = graph.getVersion();
        graph.recomputeBlocked();

        CHECK(graph.isNodeBlocked(first) == incremental[0]);
        CHECK(graph.isNodeBlocked(second) == incremental[1]);
        CHECK(graph.isNodeBlocked(third) == incremental[2]);
        CHECK(graph.getVersion() == version);
        REQUIRE(graph.setObstacleActive(circle, false));
        CHECK_FALSE(graph.isNodeBlocked(first));
        REQUIRE(graph.setObstacleActive(circle, true));
        CHECK(graph.isNodeBlocked(first));
        REQUIRE(graph.removeObstacle(box));
        CHECK_FALSE(graph.isNodeBlocked(second));
    }

    TEST_CASE("Moving an obstacle updates blocked nodes and graph version", "[ai][navgraph]")
    {
        NavGraph graph;
        const auto first = graph.addNode({0.0F, 0.0F});
        const auto second = graph.addNode({2.0F, 0.0F});
        const auto obstacle = graph.addObstacle({0.0F, 0.0F}, ObstacleShape::Circle, 0.5F);
        const auto oldVersion = graph.getVersion();

        REQUIRE(graph.moveObstacle(obstacle, {2.0F, 0.0F}));

        CHECK(graph.isNodeAvailable(first));
        CHECK(graph.isNodeBlocked(second));
        CHECK(graph.getVersion() != oldVersion);
        CHECK_THROWS_AS(graph.moveObstacle(obstacle, {std::numeric_limits<float>::infinity(), 0.0F}),
                        std::invalid_argument);
    }

    TEST_CASE("NavGraph validates obstacle geometry and generation handles", "[ai][navgraph]")
    {
        NavGraph graph;
        const auto node = graph.addNode({0.0F, 0.0F});

        CHECK_THROWS_AS(graph.addObstacle({0.0F, 0.0F}, ObstacleShape::Circle, 0.0F), std::invalid_argument);
        CHECK_THROWS_AS(graph.addObstacle({0.0F, 0.0F}, ObstacleShape::Box, 0.0F, {-1.0F, 1.0F}),
                        std::invalid_argument);
        CHECK_THROWS_AS(graph.addObstacle({std::numeric_limits<float>::infinity(), 0.0F}, ObstacleShape::Circle, 1.0F),
                        std::invalid_argument);

        const auto oldHandle = graph.addObstacle({0.0F, 0.0F}, ObstacleShape::Circle, 1.0F);
        REQUIRE(graph.removeObstacle(oldHandle));
        CHECK_FALSE(graph.getObstacle(oldHandle).has_value());
        CHECK(graph.isNodeAvailable(node));

        const auto newHandle = graph.addObstacle({0.0F, 0.0F}, ObstacleShape::Circle, 1.0F);
        CHECK(newHandle.id == oldHandle.id);
        CHECK(newHandle.generation != oldHandle.generation);
        CHECK_FALSE(graph.removeObstacle(oldHandle));
        CHECK(graph.isNodeBlocked(node));
    }

    TEST_CASE("NavGraph clear invalidates obstacle handles and clears graph data", "[ai][navgraph]")
    {
        NavGraph graph;
        const auto node = graph.addNode({0.0F, 0.0F});
        REQUIRE(graph.addEdge(node, node, 1.0F));
        const auto obstacle = graph.addObstacle({0.0F, 0.0F}, ObstacleShape::Circle, 1.0F);
        const auto oldVersion = graph.getVersion();

        graph.clear();

        CHECK(graph.getNodeCount() == 0);
        CHECK(graph.getNeighbors(node).empty());
        CHECK_FALSE(graph.getObstacle(obstacle).has_value());
        CHECK_FALSE(graph.removeObstacle(obstacle));
        CHECK(graph.getVersion() != oldVersion);

        const auto reused = graph.addObstacle({0.0F, 0.0F}, ObstacleShape::Circle, 1.0F);
        CHECK(reused.id == obstacle.id);
        CHECK(reused.generation != obstacle.generation);
    }
} // namespace engine::subsystems
