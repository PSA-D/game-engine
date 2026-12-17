#include "DemoAIOverlay.h"
#include "DemoEnemies.h"

#include "core/facades/InputFacadeBinding.h"
#include "runtime/Level.h"
#include "runtime/Scene.h"
#include "subsystems/input/InputSubsystem.h"
#include "support/FakeInputSource.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("AI overlay shows the graph and current routes only while enabled", "[demo][ai-overlay]")
{
    engine::subsystems::AISubsystem ai;
    engine::Scene scene{1, "Demo"};
    auto& level = scene.createLevel("Level");
    auto& region = level.createRegion("Region");
    REQUIRE(level.activateRegion(region));
    REQUIRE(scene.activateLevel(level));
    auto& player = region.createGameObject("Player");
    player.getTransform().setLocalPosition({0.0F, demo::enemyY});
    const auto handles = demo::createEnemies(ai, region, player, {});
    scene.updateBehaviours();
    ai.update(0.25F, scene);
    auto& overlay = region.createGameObject("Overlay").addComponent<demo::AIOverlay>(ai, engine::TextureHandle{}, handles);

    overlay.refresh();
    CHECK(region.findGameObjectByName("AI debug primitive") == nullptr);
    overlay.setVisible(true);
    overlay.refresh();
    std::size_t graphEdges = 0;
    std::size_t graphNodes = 0;
    std::size_t pathSegments = 0;
    bool foundStartConnector = false;
    for (auto* object : region.getGameObjects())
    {
        if (object->getName() != "AI debug primitive")
            continue;
        const auto* sprite = object->getComponent<engine::SpriteRenderer>();
        REQUIRE(sprite != nullptr);
        REQUIRE(sprite->isEnabled());
        const auto& params = sprite->getDrawParams();
        if (params.orderInLayer == 0)
            ++graphEdges;
        else if (params.orderInLayer == 1)
            ++graphNodes;
        else if (params.orderInLayer == 2)
        {
            ++pathSegments;
            const auto position = object->getTransform().getLocalPosition();
            if (params.tint == engine::Color{255, 100, 230, 255} &&
                position.x == Catch::Approx(0.75F) &&
                position.y == Catch::Approx(demo::enemyY - 0.275F) &&
                params.destRect.size.x == Catch::Approx(55.0F))
                foundStartConnector = true;
        }

    }
    CHECK(graphEdges == 24);
    CHECK(graphNodes == 25);
    CHECK(pathSegments >= 3);
    CHECK(foundStartConnector);

    ai.update(1.0F, scene);
    overlay.refresh();
    for (auto* object : region.getGameObjects())
    {
        if (object->getName() != "AI debug primitive")
            continue;
        const auto* sprite = object->getComponent<engine::SpriteRenderer>();
        REQUIRE(sprite != nullptr);
        if (sprite->isEnabled())
            CHECK(sprite->getDrawParams().orderInLayer != 2);
    }

    overlay.setVisible(false);
    for (auto* object : region.getGameObjects())
        if (object->getName() == "AI debug primitive")
            CHECK_FALSE(object->getComponent<engine::SpriteRenderer>()->isEnabled());
    overlay.setVisible(true);
    overlay.refresh();
    CHECK(region.findGameObjectByName("AI debug primitive")->getComponent<engine::SpriteRenderer>()->isEnabled());
}

TEST_CASE("F11 toggles the AI overlay without repeating while held", "[demo][ai-overlay]")
{
    engine::testing::FakeInputSource source;
    engine::subsystems::InputSubsystem input{source};
    struct InputBinding
    {
        explicit InputBinding(engine::subsystems::InputSubsystem& subsystem) { engine::bindInputFacade(subsystem); }
        ~InputBinding() { engine::unbindInputFacade(); }
    } binding{input};

    engine::subsystems::AISubsystem ai;
    static_cast<void>(ai.getNavGraph().addNode({0.0F, 0.0F}));
    engine::Region region{"Demo"};
    auto& overlay = region.createGameObject("Overlay").addComponent<demo::AIOverlay>(
        ai, engine::TextureHandle{}, std::vector<engine::subsystems::AgentHandle>{});

    source.pushKey(engine::KeyCode::F11, true);
    input.update();
    overlay.update();
    auto* node = region.findGameObjectByName("AI debug primitive");
    REQUIRE(node != nullptr);
    REQUIRE(node->getComponent<engine::SpriteRenderer>()->isEnabled());

    input.update();
    overlay.update();
    CHECK(node->getComponent<engine::SpriteRenderer>()->isEnabled());

    source.pushKey(engine::KeyCode::F11, false);
    input.update();
    overlay.update();
    source.pushKey(engine::KeyCode::F11, true);
    input.update();
    overlay.update();
    CHECK_FALSE(node->getComponent<engine::SpriteRenderer>()->isEnabled());
}
