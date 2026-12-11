// Laag: UNIT. De test-hulpen zelf: SpyPhysicsWorld en PhysicsTestScene.
// Als deze niet kloppen, zeggen de tests van stap 7 t/m 10 niets.

#include "SpyPhysicsWorld.h"

#include "PhysicsTestScene.h"
#include "runtime/Rigidbody.h"

#include <catch2/catch_test_macros.hpp>

namespace engine::subsystems::test
{
    TEST_CASE("SpyPhysicsWorld houdt bodies en vormen bij", "[unit][physics]")
    {
        SpyPhysicsWorld::Calls calls;
        SpyPhysicsWorld world{calls};

        const BodyHandle body = world.createBody(BodyDesc{.type = BodyType::Static, .position = {1.0F, 2.0F}});

        SECTION("Een nieuwe body is geldig en staat op de positie uit de desc")
        {
            REQUIRE(world.isValid(body));
            CHECK(calls.aliveBodyCount() == 1);
            CHECK(calls.bodies[body.id].desc.type == BodyType::Static);
            CHECK(world.getBodyState(body).position == Vector2{1.0F, 2.0F});
        }

        SECTION("Vormen komen bij de goede body")
        {
            ShapeDesc circle;
            circle.type = ShapeType::Circle;
            circle.radius = 0.5F;
            const ShapeHandle shape = world.addShape(body, circle);

            CHECK(shape.id != ShapeHandle::invalidId);
            REQUIRE(calls.shapesOf(body.id).size() == 1);
            CHECK(calls.shapesOf(body.id)[0].radius == 0.5F);
        }

        SECTION("destroyBody maakt de body ongeldig en haalt zijn vormen weg")
        {
            static_cast<void>(world.addShape(body, ShapeDesc{}));
            world.destroyBody(body);

            CHECK_FALSE(world.isValid(body));
            CHECK(calls.aliveBodyCount() == 0);
            CHECK(calls.shapesOf(body.id).empty());
            CHECK(world.addShape(body, ShapeDesc{}).id == ShapeHandle::invalidId);
        }

        SECTION("Opdrachten worden opgeteld en geteld")
        {
            world.applyForce(body, {1.0F, 0.0F});
            world.applyForce(body, {2.0F, 1.0F});
            world.applyImpulse(body, {0.0F, -3.0F});
            world.setVelocity(body, {4.0F, 0.0F});
            world.setAngularVelocity(body, 0.5F);
            world.setBodyTransform(body, {9.0F, 9.0F}, 1.0F);
            world.setBodyEnabled(body, false);

            const auto& recorded = calls.bodies[body.id];
            CHECK(recorded.totalForce == Vector2{3.0F, 1.0F});
            CHECK(recorded.totalImpulse == Vector2{0.0F, -3.0F});
            CHECK(recorded.velocitySets == 1);
            CHECK(recorded.angularVelocitySets == 1);
            CHECK(world.getBodyState(body).angularVelocity == 0.5F);
            CHECK(recorded.transformSets == 1);
            CHECK_FALSE(recorded.enabled);
            CHECK(world.getBodyState(body).position == Vector2{9.0F, 9.0F});
        }

        SECTION("De test kan beweging naspelen")
        {
            calls.bodies[body.id].state.position = {5.0F, 3.0F};

            CHECK(world.getBodyState(body).position == Vector2{5.0F, 3.0F});
        }
    }

    TEST_CASE("SpyPhysicsWorld geeft opgegeven contacten één keer terug", "[unit][physics]")
    {
        SpyPhysicsWorld::Calls calls;
        SpyPhysicsWorld world{calls};
        calls.contactsToReport.push_back(ContactEvent{});

        CHECK(world.pollContacts().size() == 1);
        CHECK(world.pollContacts().empty());
    }

    TEST_CASE("PhysicsTestScene: gespawnde objecten zijn zichtbaar in de scene", "[unit][physics]")
    {
        PhysicsTestScene test;

        GameObject& ball = test.spawn("Ball", {3.0F, 4.0F});
        static_cast<void>(ball.addComponent<Rigidbody>());

        CHECK(ball.getTransform().getWorldPosition() == Vector2{3.0F, 4.0F});
        CHECK(test.scene.find("Ball") == &ball);
        CHECK(test.scene.findComponents<Rigidbody>().size() == 1);
    }
} // namespace engine::subsystems::test
