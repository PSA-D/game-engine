// Laag: UNIT. De Physics-facade: wat de game ziet. Gekoppeld aan een PhysicsSubsystem met een SpyPhysicsWorld
// en een echte SceneManager, precies zoals EngineImpl dat doet.

#include "SpyPhysicsWorld.h"
#include "core/facades/PhysicsFacadeBinding.h"
#include "facades/Physics.h"
#include "runtime/BoxCollider.h"
#include "runtime/EventBus.h"
#include "runtime/GameObject.h"
#include "runtime/Level.h"
#include "runtime/Region.h"
#include "runtime/Scene.h"
#include "runtime/SceneManager.h"
#include "subsystems/physics/PhysicsSubsystem.h"

#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <stdexcept>

namespace engine::subsystems::test
{
    namespace
    {
        constexpr float testStep{0.125F};

        // Koppelt de facade voor de duur van een test, en ontkoppelt hem altijd weer (ook bij een mislukte CHECK).
        struct BoundFacade
        {
            SpyPhysicsWorld::Calls calls;
            PhysicsSubsystem physics{std::make_unique<SpyPhysicsWorld>(calls), testStep};
            EventBus eventBus;
            SceneManager sceneManager{eventBus};

            BoundFacade()
            {
                bindPhysicsFacade(physics, sceneManager);
            }
            ~BoundFacade()
            {
                unbindPhysicsFacade();
            }
            BoundFacade(const BoundFacade&) = delete;
            auto operator=(const BoundFacade&) -> BoundFacade& = delete;
            BoundFacade(BoundFacade&&) = delete;
            auto operator=(BoundFacade&&) -> BoundFacade& = delete;

            // Een actieve scene met één muur, al gesynct naar de spy-world.
            GameObject& activateSceneWithWall()
            {
                Scene& scene = sceneManager.createScene("Game");
                Level& level = scene.createLevel("Level");
                Region& region = level.createRegion("Main");
                level.activateRegion(region);
                scene.activateLevel(level);
                REQUIRE(sceneManager.activateScene(scene));

                GameObject& wall = region.createGameObject("Wall");
                static_cast<void>(wall.addComponent<BoxCollider>());
                physics.update(testStep, scene);
                return wall;
            }
        };
    } // namespace

    TEST_CASE("Physics::raycast zonder engine gooit std::logic_error", "[unit][physics][facade]")
    {
        CHECK_THROWS_AS(Physics::raycast({0.0F, 0.0F}, {1.0F, 0.0F}, 10.0F), std::logic_error);
    }

    TEST_CASE("Physics::raycast zonder actieve scene raakt niets", "[unit][physics][facade]")
    {
        BoundFacade facade;

        CHECK_FALSE(Physics::raycast({0.0F, 0.0F}, {1.0F, 0.0F}, 10.0F).has_value());
        CHECK(facade.calls.raycasts.empty()); // de world is niet eens gevraagd
    }

    TEST_CASE("Physics::raycast geeft de straal door, standaard met alle layers", "[unit][physics][facade]")
    {
        BoundFacade facade;
        static_cast<void>(facade.activateSceneWithWall());

        static_cast<void>(Physics::raycast({1.0F, 2.0F}, {0.0F, 1.0F}, 3.0F));
        static_cast<void>(Physics::raycast({1.0F, 2.0F}, {0.0F, 1.0F}, 3.0F, 1U << 4U));

        REQUIRE(facade.calls.raycasts.size() == 2);
        CHECK(facade.calls.raycasts[0].origin == Vector2{1.0F, 2.0F});
        CHECK(facade.calls.raycasts[0].direction == Vector2{0.0F, 1.0F});
        CHECK(facade.calls.raycasts[0].maxDistance == 3.0F);
        CHECK(facade.calls.raycasts[0].layerMask == Physics::allLayers);
        CHECK(facade.calls.raycasts[1].layerMask == 1U << 4U);
    }

    TEST_CASE("Physics::raycast geeft het geraakte GameObject terug", "[unit][physics][facade]")
    {
        BoundFacade facade;
        GameObject& wall = facade.activateSceneWithWall();
        facade.calls.raycastResult = RaycastHit{.body = BodyHandle{.id = 0},
                                                .shape = ShapeHandle{.id = 0},
                                                .point = {0.5F, 0.0F},
                                                .normal = {-1.0F, 0.0F},
                                                .distance = 2.5F};

        const auto hit = Physics::raycast({-2.0F, 0.0F}, {1.0F, 0.0F}, 10.0F);

        REQUIRE(hit.has_value());
        CHECK(hit->gameObject == &wall);
        CHECK(hit->collider == wall.getComponent<BoxCollider>());
        CHECK(hit->point == Vector2{0.5F, 0.0F});
        CHECK(hit->normal == Vector2{-1.0F, 0.0F});
        CHECK(hit->distance == 2.5F);
    }

    TEST_CASE("Physics-facade is na het ontkoppelen niet meer bruikbaar", "[unit][physics][facade]")
    {
        {
            BoundFacade facade;
            CHECK_NOTHROW(Physics::raycast({0.0F, 0.0F}, {1.0F, 0.0F}, 1.0F));
        }

        CHECK_THROWS_AS(Physics::raycast({0.0F, 0.0F}, {1.0F, 0.0F}, 1.0F), std::logic_error);
    }
} // namespace engine::subsystems::test
