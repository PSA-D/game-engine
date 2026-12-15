// Laag: UNIT. PhysicsSubsystem::raycast met een SpyPhysicsWorld: de vertaling van een treffer in de world
// (shape-handle) naar wat de game kent (GameObject + Collider), en dat er nooit een verlopen pointer terugkomt.

#include "PhysicsTestScene.h"
#include "SpyPhysicsWorld.h"
#include "runtime/BoxCollider.h"
#include "runtime/CircleCollider.h"
#include "runtime/Region.h"
#include "subsystems/physics/PhysicsSubsystem.h"

#include <catch2/catch_test_macros.hpp>
#include <memory>

namespace engine::subsystems::test
{
    namespace
    {
        constexpr float testStep{0.125F};

        // Een PhysicsSubsystem met een spy-world en een scene met één muur (static, één BoxCollider).
        struct RaycastFixture
        {
            SpyPhysicsWorld::Calls calls;
            PhysicsSubsystem physics{std::make_unique<SpyPhysicsWorld>(calls), testStep};
            PhysicsTestScene test;
            GameObject& wall = test.spawn("Wall", {5.0F, 0.0F});
            BoxCollider& wallCollider = wall.addComponent<BoxCollider>();

            RaycastFixture()
            {
                physics.update(testStep, test.scene); // maakt de body en de shape in de spy
            }

            // Laat de spy-world melden dat de straal shape `shapeId` raakt.
            void reportHitOn(std::uint32_t shapeId)
            {
                calls.raycastResult = RaycastHit{.body = BodyHandle{.id = calls.shapes.at(shapeId).bodyId},
                                                 .shape = ShapeHandle{.id = shapeId},
                                                 .point = {4.5F, 0.0F},
                                                 .normal = {-1.0F, 0.0F},
                                                 .distance = 4.5F};
            }

            [[nodiscard]] std::optional<RaycastResult> castRight() const
            {
                return physics.raycast({0.0F, 0.0F}, {1.0F, 0.0F}, 10.0F, ShapeDesc::allLayers, test.scene);
            }
        };
    } // namespace

    TEST_CASE("PhysicsSubsystem::raycast geeft de straal ongewijzigd door aan de world", "[unit][physics]")
    {
        RaycastFixture fixture;

        const auto result = fixture.physics.raycast({1.0F, 2.0F}, {0.0F, 3.0F}, 7.5F, 0b100U, fixture.test.scene);

        CHECK_FALSE(result.has_value()); // de spy raakt standaard niets
        REQUIRE(fixture.calls.raycasts.size() == 1);
        const auto& call = fixture.calls.raycasts[0];
        CHECK(call.origin == Vector2{1.0F, 2.0F});
        CHECK(call.direction == Vector2{0.0F, 3.0F});
        CHECK(call.maxDistance == 7.5F);
        CHECK(call.layerMask == 0b100U);
    }

    TEST_CASE("PhysicsSubsystem::raycast vertaalt een treffer naar GameObject en Collider", "[unit][physics]")
    {
        RaycastFixture fixture;
        fixture.reportHitOn(0);

        const auto result = fixture.castRight();

        REQUIRE(result.has_value());
        CHECK(result->gameObject == &fixture.wall);
        CHECK(result->collider == &fixture.wallCollider);
        CHECK(result->point == Vector2{4.5F, 0.0F});
        CHECK(result->normal == Vector2{-1.0F, 0.0F});
        CHECK(result->distance == 4.5F);
    }

    TEST_CASE("PhysicsSubsystem::raycast: bij meerdere colliders komt de geraakte collider terug", "[unit][physics]")
    {
        RaycastFixture fixture;
        auto& sensor = fixture.wall.addComponent<CircleCollider>(2.0F);
        sensor.setTrigger(true);
        fixture.physics.update(testStep, fixture.test.scene); // opnieuw opgebouwd: nu twee shapes

        // De nieuwe body heeft shape 1 (box) en shape 2 (cirkel); de oude shape 0 is weg.
        REQUIRE(fixture.calls.shapes.size() == 3);
        fixture.reportHitOn(2);

        const auto result = fixture.castRight();

        REQUIRE(result.has_value());
        CHECK(result->gameObject == &fixture.wall);
        CHECK(result->collider == &sensor);
        CHECK(result->collider->isTrigger());
    }

    TEST_CASE("PhysicsSubsystem::raycast geeft nooit een verlopen object of collider terug", "[unit][physics]")
    {
        RaycastFixture fixture;
        fixture.reportHitOn(0);
        REQUIRE(fixture.castRight().has_value());

        // Telkens gebeurt er iets tussen de laatste update en de raycast (zoals in een script).
        SECTION("Shape onbekend bij het subsystem")
        {
            fixture.calls.raycastResult->shape = ShapeHandle{.id = 99};
            CHECK_FALSE(fixture.castRight().has_value());
        }

        SECTION("Oude shape-handle van een opnieuw opgebouwde body")
        {
            fixture.wallCollider.setSize({2.0F, 2.0F});
            fixture.physics.update(testStep, fixture.test.scene);

            CHECK_FALSE(fixture.castRight().has_value()); // shape 0 bestaat niet meer
        }

        SECTION("Collider net verwijderd")
        {
            REQUIRE(fixture.wall.removeComponent<BoxCollider>());
            CHECK_FALSE(fixture.castRight().has_value());
        }

        SECTION("Collider net uitgeschakeld")
        {
            fixture.wallCollider.setEnabled(false);
            CHECK_FALSE(fixture.castRight().has_value());
        }

        SECTION("Object vernietigd (nog niet opgeruimd)")
        {
            fixture.wall.destroy();
            CHECK_FALSE(fixture.castRight().has_value());
        }

        SECTION("Object vernietigd en opgeruimd")
        {
            fixture.wall.destroy();
            fixture.test.scene.processPendingDestruction();
            CHECK_FALSE(fixture.castRight().has_value());
        }

        SECTION("Andere Region actief")
        {
            Region& other = fixture.test.level->createRegion("Other");
            fixture.test.level->activateRegion(other);
            CHECK_FALSE(fixture.castRight().has_value());
        }
    }
} // namespace engine::subsystems::test
