// Laag: UNIT. PhysicsSubsystem met een SpyPhysicsWorld:
// syncBodies (stap 7), pushToWorld (stap 8) en writeBackTransforms (stap 9).

#include "PhysicsTestScene.h"
#include "SpyPhysicsWorld.h"
#include "runtime/BoxCollider.h"
#include "runtime/CircleCollider.h"
#include "runtime/Region.h"
#include "runtime/Rigidbody.h"
#include "subsystems/physics/PhysicsSubsystem.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <memory>

namespace engine::subsystems::test
{
    namespace
    {
        using Catch::Matchers::WithinAbs;

        constexpr float testStep{0.125F};
        constexpr double tolerance{1.0e-4};

        // Een PhysicsSubsystem met een spy-world en een scene. frame() = één update van precies één step.
        struct PhysicsFixture
        {
            SpyPhysicsWorld::Calls calls;
            PhysicsSubsystem physics{std::make_unique<SpyPhysicsWorld>(calls), testStep};
            PhysicsTestScene test;

            void frame()
            {
                physics.update(testStep, test.scene);
            }
        };
    } // namespace

    // ───────────────────────── Stap 7: syncBodies ─────────────────────────

    TEST_CASE("syncBodies maakt een body voor elk physics-object", "[unit][physics]")
    {
        PhysicsFixture fixture;

        SECTION("Rigidbody + CircleCollider: een dynamic body met een cirkel, op de plek van de Transform")
        {
            GameObject& ball = fixture.test.spawn("Ball", {3.0F, -2.0F});
            static_cast<void>(ball.addComponent<Rigidbody>());
            static_cast<void>(ball.addComponent<CircleCollider>(0.75F));

            fixture.frame();

            REQUIRE(fixture.calls.aliveBodyCount() == 1);
            const auto& body = fixture.calls.bodies[0];
            CHECK(body.desc.type == BodyType::Dynamic);
            CHECK(body.desc.position == Vector2{3.0F, -2.0F});
            const auto shapes = fixture.calls.shapesOf(0);
            REQUIRE(shapes.size() == 1);
            CHECK(shapes[0].type == ShapeType::Circle);
            CHECK(shapes[0].radius == 0.75F);
        }

        SECTION("Alleen een collider: een static body")
        {
            static_cast<void>(fixture.test.spawn("Floor").addComponent<BoxCollider>(Vector2{10.0F, 1.0F}));

            fixture.frame();

            REQUIRE(fixture.calls.aliveBodyCount() == 1);
            CHECK(fixture.calls.bodies[0].desc.type == BodyType::Static);
        }

        SECTION("Alleen een Rigidbody: een body zonder vormen")
        {
            static_cast<void>(fixture.test.spawn("Ghost").addComponent<Rigidbody>());

            fixture.frame();

            REQUIRE(fixture.calls.aliveBodyCount() == 1);
            CHECK(fixture.calls.shapesOf(0).empty());
        }

        SECTION("Twee colliders: één body met twee vormen")
        {
            GameObject& player = fixture.test.spawn("Player");
            static_cast<void>(player.addComponent<Rigidbody>());
            static_cast<void>(player.addComponent<BoxCollider>());
            static_cast<void>(player.addComponent<CircleCollider>());

            fixture.frame();

            REQUIRE(fixture.calls.aliveBodyCount() == 1);
            CHECK(fixture.calls.shapesOf(0).size() == 2);
        }

        SECTION("Instellingen van de Rigidbody komen in de body")
        {
            auto& rigidbody = fixture.test.spawn("Crate").addComponent<Rigidbody>(BodyType::Kinematic);
            rigidbody.setGravityScale(0.5F);
            rigidbody.setLinearDamping(0.1F);
            rigidbody.setAngularDamping(0.2F);
            rigidbody.setFixedRotation(true);

            fixture.frame();

            const BodyDesc& desc = fixture.calls.bodies[0].desc;
            CHECK(desc.type == BodyType::Kinematic);
            CHECK(desc.gravityScale == 0.5F);
            CHECK(desc.linearDamping == 0.1F);
            CHECK(desc.angularDamping == 0.2F);
            CHECK(desc.fixedRotation);
        }

        SECTION("De massa wordt omgezet naar density (B2)")
        {
            GameObject& crate = fixture.test.spawn("Crate");
            crate.addComponent<Rigidbody>().setMass(4.0F);
            static_cast<void>(crate.addComponent<BoxCollider>(Vector2{2.0F, 1.0F}));

            fixture.frame();

            CHECK_THAT(fixture.calls.shapesOf(0)[0].density, WithinAbs(2.0, tolerance));
        }

        SECTION("Een object met alleen een uitgeschakelde collider krijgt geen body")
        {
            fixture.test.spawn("Off").addComponent<BoxCollider>().setEnabled(false);

            fixture.frame();

            CHECK(fixture.calls.bodies.empty());
        }
    }

    TEST_CASE("syncBodies houdt de bodies bij als er iets verandert", "[unit][physics]")
    {
        PhysicsFixture fixture;
        GameObject& ball = fixture.test.spawn("Ball", {1.0F, 1.0F});
        auto& rigidbody = ball.addComponent<Rigidbody>();
        auto& circle = ball.addComponent<CircleCollider>(0.5F);
        fixture.frame();
        REQUIRE(fixture.calls.bodies.size() == 1);

        SECTION("Niets veranderd: geen nieuwe body")
        {
            fixture.frame();
            fixture.frame();

            CHECK(fixture.calls.bodies.size() == 1);
            CHECK(fixture.calls.aliveBodyCount() == 1);
        }

        SECTION("Instelling van een collider veranderd: opnieuw opgebouwd, snelheid overgenomen (B5)")
        {
            fixture.calls.bodies[0].state.linearVelocity = {3.0F, 0.0F};
            fixture.calls.bodies[0].state.angularVelocity = 1.5F;
            circle.setRadius(2.0F);

            fixture.frame();

            CHECK_FALSE(fixture.calls.bodies[0].alive);
            REQUIRE(fixture.calls.aliveBodyCount() == 1);
            const auto* rebuilt = fixture.calls.lastAliveBody();
            CHECK(rebuilt->state.linearVelocity == Vector2{3.0F, 0.0F});
            CHECK(rebuilt->state.angularVelocity == 1.5F);
            CHECK(fixture.calls.shapesOf(1)[0].radius == 2.0F);
        }

        SECTION("Instelling van de Rigidbody veranderd: opnieuw opgebouwd")
        {
            rigidbody.setBodyType(BodyType::Kinematic);

            fixture.frame();

            REQUIRE(fixture.calls.aliveBodyCount() == 1);
            CHECK(fixture.calls.lastAliveBody()->desc.type == BodyType::Kinematic);
        }

        SECTION("Collider verwijderd: opnieuw opgebouwd zonder vorm")
        {
            REQUIRE(ball.removeComponent<CircleCollider>());

            fixture.frame();

            REQUIRE(fixture.calls.aliveBodyCount() == 1);
            CHECK(fixture.calls.shapesOf(1).empty());
        }

        SECTION("Collider uitgeschakeld: opnieuw opgebouwd zonder die vorm (B6)")
        {
            circle.setEnabled(false);

            fixture.frame();

            REQUIRE(fixture.calls.aliveBodyCount() == 1);
            CHECK(fixture.calls.shapesOf(1).empty());
        }

        SECTION("Rigidbody uitgeschakeld: body uit, niet opnieuw opgebouwd (B6)")
        {
            rigidbody.setEnabled(false);
            fixture.frame();

            CHECK(fixture.calls.bodies.size() == 1);
            CHECK_FALSE(fixture.calls.bodies[0].enabled);

            rigidbody.setEnabled(true);
            fixture.frame();

            CHECK(fixture.calls.bodies[0].enabled);
        }

        SECTION("Object vernietigd: body weg")
        {
            ball.destroy();
            fixture.test.scene.processPendingDestruction();

            fixture.frame();

            CHECK(fixture.calls.aliveBodyCount() == 0);
        }

        SECTION("Andere Region actief: bodies van de oude Region weg")
        {
            Region& other = fixture.test.level->createRegion("Other");
            fixture.test.level->activateRegion(other);

            fixture.frame();

            CHECK(fixture.calls.aliveBodyCount() == 0);
        }
    }

    TEST_CASE("syncBodies: Rigidbody later toegevoegd aan een static object", "[unit][physics]")
    {
        PhysicsFixture fixture;
        GameObject& crate = fixture.test.spawn("Crate");
        static_cast<void>(crate.addComponent<BoxCollider>());
        fixture.frame();
        REQUIRE(fixture.calls.bodies[0].desc.type == BodyType::Static);

        static_cast<void>(crate.addComponent<Rigidbody>());
        fixture.frame();

        REQUIRE(fixture.calls.aliveBodyCount() == 1);
        CHECK(fixture.calls.lastAliveBody()->desc.type == BodyType::Dynamic);
        CHECK(fixture.calls.shapesOf(1).size() == 1);
    }

    // ───────────────────────── Stap 8: pushToWorld ─────────────────────────

    TEST_CASE("pushToWorld geeft de opdrachten van de game door", "[unit][physics]")
    {
        PhysicsFixture fixture;
        auto& rigidbody = fixture.test.spawn("Ball").addComponent<Rigidbody>();
        fixture.frame();

        SECTION("addForce telt op en komt één keer aan, als impuls van kracht × frametijd (B9)")
        {
            rigidbody.addForce({1.0F, 0.0F});
            rigidbody.addForce({1.0F, 0.0F});
            fixture.frame();
            CHECK(fixture.calls.bodies[0].totalImpulse == Vector2{2.0F * testStep, 0.0F});

            fixture.frame();
            CHECK(fixture.calls.bodies[0].totalImpulse == Vector2{2.0F * testStep, 0.0F});
        }

        SECTION("addForce en addImpulse in dezelfde frame worden samen doorgegeven")
        {
            rigidbody.addForce({8.0F, 0.0F});
            rigidbody.addImpulse({0.0F, -1.0F});
            fixture.frame();

            CHECK(fixture.calls.bodies[0].totalImpulse == Vector2{8.0F * testStep, -1.0F});
        }

        SECTION("addImpulse komt aan")
        {
            rigidbody.addImpulse({0.0F, -8.0F});
            fixture.frame();

            CHECK(fixture.calls.bodies[0].totalImpulse == Vector2{0.0F, -8.0F});
        }

        SECTION("setVelocity komt aan")
        {
            rigidbody.setVelocity({4.0F, 1.0F});
            fixture.frame();

            CHECK(fixture.calls.bodies[0].velocitySets == 1);
            CHECK(fixture.calls.bodies[0].state.linearVelocity == Vector2{4.0F, 1.0F});
        }

        SECTION("Opdrachten aan een uitgeschakelde Rigidbody vervallen")
        {
            rigidbody.setEnabled(false);
            rigidbody.addForce({5.0F, 0.0F});
            fixture.frame();

            rigidbody.setEnabled(true);
            fixture.frame();

            CHECK(fixture.calls.bodies[0].totalForce == Vector2{});
            CHECK(fixture.calls.bodies[0].totalImpulse == Vector2{});
        }
    }

    TEST_CASE("addForce werkt even sterk bij elke framerate (B9)", "[unit][physics]")
    {
        // Eén seconde lang elke frame dezelfde kracht. De backend wist krachten na elke step, dus zonder
        // B9 zou de uitkomst afhangen van hoeveel steps er in een frame vallen (0, 1 of meer).
        constexpr float force{6.0F};
        constexpr double expectedImpulse{6.0}; // kracht × 1 seconde

        const auto totalImpulseAt = [](int framesPerSecond)
        {
            SpyPhysicsWorld::Calls calls;
            PhysicsSubsystem physics{std::make_unique<SpyPhysicsWorld>(calls), 1.0F / 60.0F};
            PhysicsTestScene test;
            auto& rigidbody = test.spawn("Car").addComponent<Rigidbody>();

            const float frameTime = 1.0F / static_cast<float>(framesPerSecond);
            for (int frame = 0; frame < framesPerSecond; ++frame)
            {
                rigidbody.addForce({force, 0.0F});
                physics.update(frameTime, test.scene);
            }
            return calls.bodies[0].totalImpulse.x;
        };

        CHECK_THAT(totalImpulseAt(30), WithinAbs(expectedImpulse, 1.0e-3));
        CHECK_THAT(totalImpulseAt(60), WithinAbs(expectedImpulse, 1.0e-3));
        CHECK_THAT(totalImpulseAt(144), WithinAbs(expectedImpulse, 1.0e-3));
    }

    TEST_CASE("addForce: een haperende frame telt niet langer dan maxAccumulatedTime", "[unit][physics]")
    {
        PhysicsFixture fixture;
        auto& rigidbody = fixture.test.spawn("Ball").addComponent<Rigidbody>();
        fixture.frame();

        rigidbody.addForce({1.0F, 0.0F});
        fixture.physics.update(5.0F, fixture.test.scene); // bijv. na een breakpoint

        CHECK(fixture.calls.bodies[0].totalImpulse == Vector2{PhysicsSubsystem::maxAccumulatedTime, 0.0F});
    }

    TEST_CASE("pushToWorld zet de body neer waar de game het object heeft neergezet (B8)", "[unit][physics]")
    {
        PhysicsFixture fixture;
        GameObject& wall = fixture.test.spawn("Wall", {0.0F, 0.0F});
        static_cast<void>(wall.addComponent<BoxCollider>());
        fixture.frame();
        REQUIRE(fixture.calls.bodies[0].transformSets == 0);

        wall.getTransform().setLocalPosition({5.0F, 0.0F});
        fixture.frame();

        CHECK(fixture.calls.bodies[0].transformSets == 1);
        CHECK(fixture.calls.bodies[0].state.position == Vector2{5.0F, 0.0F});

        fixture.frame();
        CHECK(fixture.calls.bodies[0].transformSets == 1); // niet opnieuw verplaatst
    }

    // ───────────────────────── Stap 9: writeBackTransforms ─────────────────────────

    TEST_CASE("writeBackTransforms zet de uitkomst van physics in de Transform", "[unit][physics]")
    {
        PhysicsFixture fixture;

        SECTION("Positie, rotatie en snelheid van een dynamic body")
        {
            GameObject& ball = fixture.test.spawn("Ball");
            auto& rigidbody = ball.addComponent<Rigidbody>();
            fixture.frame();

            fixture.calls.bodies[0].state.position = {5.0F, 3.0F};
            fixture.calls.bodies[0].state.rotation = 0.5F;
            fixture.calls.bodies[0].state.linearVelocity = {1.0F, 2.0F};
            fixture.frame();

            CHECK(ball.getTransform().getWorldPosition() == Vector2{5.0F, 3.0F});
            CHECK_THAT(ball.getTransform().getWorldRotation(), WithinAbs(0.5, tolerance));
            CHECK(rigidbody.getVelocity() == Vector2{1.0F, 2.0F});
        }

        SECTION("De write-back telt niet als verplaatsing door de game")
        {
            static_cast<void>(fixture.test.spawn("Ball").addComponent<Rigidbody>());
            fixture.frame();

            fixture.calls.bodies[0].state.position = {5.0F, 3.0F};
            fixture.frame();
            fixture.frame();

            CHECK(fixture.calls.bodies[0].transformSets == 0);
        }

        SECTION("Een static body wordt niet teruggeschreven")
        {
            GameObject& floor = fixture.test.spawn("Floor", {0.0F, 10.0F});
            static_cast<void>(floor.addComponent<BoxCollider>());
            fixture.frame();

            fixture.calls.bodies[0].state.position = {99.0F, 99.0F};
            fixture.frame();

            CHECK(floor.getTransform().getWorldPosition() == Vector2{0.0F, 10.0F});
        }

        SECTION("Een object met een parent krijgt de goede wereldpositie")
        {
            GameObject& parent = fixture.test.spawn("Parent", {10.0F, 0.0F});
            GameObject& child = fixture.test.spawn("Child");
            REQUIRE(child.setParent(&parent, false));
            static_cast<void>(child.addComponent<Rigidbody>());
            fixture.frame();

            fixture.calls.bodies[0].state.position = {15.0F, 5.0F};
            fixture.frame();

            const Vector2 world = child.getTransform().getWorldPosition();
            CHECK_THAT(world.x, WithinAbs(15.0, tolerance));
            CHECK_THAT(world.y, WithinAbs(5.0, tolerance));
            CHECK(fixture.calls.bodies[0].transformSets == 0);
        }
    }
} // namespace engine::subsystems::test
