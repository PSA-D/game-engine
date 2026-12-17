#include "DemoEnemies.h"

#include "runtime/Level.h"
#include "runtime/Scene.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Demo enemies switch between idle, patrol and chase", "[demo][ai]")
{
    using engine::subsystems::AgentBehavior;
    engine::subsystems::AISubsystem ai;
    engine::Scene scene{1, "Demo"};
    auto& level = scene.createLevel("Level");
    auto& region = level.createRegion("Region");
    REQUIRE(level.activateRegion(region));
    REQUIRE(scene.activateLevel(level));
    auto& player = region.createGameObject("Player");
    player.getTransform().setLocalPosition({-4.8F, 2.2F});
    demo::createEnemies(ai, region, player, {});
    const auto enemies = scene.findComponents<engine::subsystems::AiAgent>();
    REQUIRE(enemies.size() == 3);
    auto& enemy = enemies.front()->getOwner();
    const auto handle = enemies.front()->getHandle();
    auto* sprite = enemy.getComponent<engine::SpriteRenderer>();
    REQUIRE(sprite != nullptr);

    scene.updateBehaviours();
    ai.update(1.0F, scene);
    CHECK(ai.getAgentBehavior(handle) == AgentBehavior::Idle);
    CHECK(sprite->getDrawParams().tint == engine::Color{100, 175, 255, 255});
    CHECK(enemy.getTransform().getLocalPosition().x == Catch::Approx(1.0F));

    ai.update(1.1F, scene);
    scene.updateBehaviours();
    CHECK(ai.getAgentBehavior(handle) == AgentBehavior::Patrol);
    CHECK(sprite->getDrawParams().tint == engine::Color{255, 215, 80, 255});
    CHECK(enemy.getTransform().getLocalPosition().x < 1.0F);

    player.getTransform().setLocalPosition({-1.0F, -1.0F});
    scene.updateBehaviours();
    const float beforeChase = enemy.getTransform().getLocalPosition().x;
    ai.update(0.1F, scene);
    scene.updateBehaviours();
    CHECK(ai.getAgentBehavior(handle) == AgentBehavior::Chase);
    CHECK(sprite->getDrawParams().tint == engine::Color{255, 95, 95, 255});
    const auto chasePosition = enemy.getTransform().getLocalPosition();
    CHECK(chasePosition.x < beforeChase);
    CHECK(chasePosition.y == Catch::Approx(demo::enemyY));

    player.getTransform().setLocalPosition({chasePosition.x - 3.0F, -1.0F});
    scene.updateBehaviours();
    ai.update(0.1F, scene);
    CHECK(ai.getAgentBehavior(handle) == AgentBehavior::Chase);

    player.getTransform().setLocalPosition({5.5F, -1.0F});
    scene.updateBehaviours();
    ai.update(0.1F, scene);
    scene.updateBehaviours();
    CHECK(ai.getAgentBehavior(handle) == AgentBehavior::Idle);
    CHECK(sprite->getDrawParams().tint == engine::Color{100, 175, 255, 255});

    ai.update(2.0F, scene);
    scene.updateBehaviours();
    CHECK(ai.getAgentBehavior(handle) == AgentBehavior::Patrol);
    CHECK(sprite->getDrawParams().tint == engine::Color{255, 215, 80, 255});
}

TEST_CASE("A nearby player immediately wakes an idle enemy", "[demo][ai]")
{
    using engine::subsystems::AgentBehavior;
    engine::subsystems::AISubsystem ai;
    engine::Scene scene{1, "Demo"};
    auto& level = scene.createLevel("Level");
    auto& region = level.createRegion("Region");
    REQUIRE(level.activateRegion(region));
    REQUIRE(scene.activateLevel(level));
    auto& player = region.createGameObject("Player");
    player.getTransform().setLocalPosition({0.0F, -1.0F});
    demo::createEnemies(ai, region, player, {});
    const auto enemies = scene.findComponents<engine::subsystems::AiAgent>();
    REQUIRE(enemies.size() == 3);

    scene.updateBehaviours();
    ai.update(0.25F, scene);
    CHECK(ai.getAgentBehavior(enemies[0]->getHandle()) == AgentBehavior::Chase);
    CHECK(ai.getAgentBehavior(enemies[1]->getHandle()) == AgentBehavior::Idle);
    CHECK(enemies[0]->getOwner().getTransform().getLocalPosition().x < 1.0F);
    CHECK(enemies[0]->getOwner().getTransform().getLocalPosition().y == Catch::Approx(demo::enemyY));
}
