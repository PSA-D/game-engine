// Laag: INTEGRATIE. PhysicsSubsystem met de echte Box2D-backend en echte GameObjects:
// precies wat de GameLoop elk frame doet (physics.update(deltaTime, scene)).

#include "PhysicsTestScene.h"
#include "backends/box2d/Box2DPhysicsWorld.h"
#include "runtime/BehaviourScript.h"
#include "runtime/BoxCollider.h"
#include "runtime/CircleCollider.h"
#include "runtime/Collision.h"
#include "runtime/Rigidbody.h"
#include "subsystems/physics/PhysicsSubsystem.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace engine::subsystems::test
{
    namespace
    {
        using Catch::Matchers::WithinAbs;

        constexpr float frameTime{1.0F / 60.0F};

        // Houdt bij welke callbacks binnenkomen, met de naam van het andere object.
        class RecordingScript final : public BehaviourScript
        {
        public:
            using BehaviourScript::BehaviourScript;

            std::vector<std::string> collisionEnters;
            std::vector<std::string> collisionExits;
            std::vector<std::string> triggerEnters;

        protected:
            void onCollisionEnter(const Collision& collision) override
            {
                collisionEnters.push_back(collision.other->getName());
            }

            void onCollisionExit(const Collision& collision) override
            {
                collisionExits.push_back(collision.other->getName());
            }

            void onTriggerEnter(Collider& other) override
            {
                triggerEnters.push_back(other.getOwner().getName());
            }
        };

        // Een scene met een vloer (bovenkant op y = 10) en een PhysicsSubsystem met Box2D, zoals in de engine.
        struct Box2DFixture
        {
            PhysicsSubsystem physics{std::make_unique<backends::Box2DPhysicsWorld>(Vector2{0.0F, 9.81F}, 4), frameTime};
            PhysicsTestScene test;
            GameObject& floor = test.spawn("Floor", {0.0F, 10.5F});

            Box2DFixture()
            {
                static_cast<void>(floor.addComponent<BoxCollider>(Vector2{20.0F, 1.0F}));
            }

            // Zoveel frames als de GameLoop in deze tijd zou draaien.
            void run(float seconds)
            {
                const int frames = static_cast<int>(seconds / frameTime);
                for (int i = 0; i < frames; ++i)
                    physics.update(frameTime, test.scene);
            }
        };
    } // namespace

    TEST_CASE("Box2D + PhysicsSubsystem: een bal valt en landt op de vloer", "[integration][physics][box2d]")
    {
        Box2DFixture fixture;
        GameObject& ball = fixture.test.spawn("Ball", {0.0F, 0.0F});
        auto& rigidbody = ball.addComponent<Rigidbody>();
        static_cast<void>(ball.addComponent<CircleCollider>(0.5F));
        auto& ballScript = ball.addComponent<RecordingScript>();
        auto& floorScript = fixture.floor.addComponent<RecordingScript>();

        SECTION("Na een halve seconde is de bal gevallen, maar nog niet geland")
        {
            fixture.run(0.5F);

            const float y = ball.getTransform().getWorldPosition().y;
            CHECK(y > 1.0F);
            CHECK(y < 9.0F);
            CHECK(rigidbody.getVelocity().y > 0.0F); // de Rigidbody kent de snelheid uit Box2D
            CHECK(ballScript.collisionEnters.empty());
        }

        SECTION("Na drie seconden ligt de bal op de vloer, en beide scripts hebben het gehoord")
        {
            fixture.run(3.0F);

            CHECK_THAT(ball.getTransform().getWorldPosition().y, WithinAbs(9.5, 0.02));
            CHECK_THAT(rigidbody.getVelocity().y, WithinAbs(0.0, 0.01));
            CHECK(ballScript.collisionEnters == std::vector<std::string>{"Floor"});
            CHECK(floorScript.collisionEnters == std::vector<std::string>{"Ball"});
        }

        SECTION("Een sprong (impuls omhoog) laat de bal los van de vloer")
        {
            fixture.run(3.0F);
            rigidbody.addImpulse({0.0F, -5.0F});
            fixture.run(0.2F);

            CHECK(ball.getTransform().getWorldPosition().y < 9.0F);
            CHECK(ballScript.collisionExits == std::vector<std::string>{"Floor"});
        }
    }

    TEST_CASE("Box2D + PhysicsSubsystem: een trigger merkt de bal zonder hem tegen te houden",
              "[integration][physics][box2d]")
    {
        Box2DFixture fixture;
        GameObject& coin = fixture.test.spawn("Coin", {0.0F, 5.0F});
        coin.addComponent<CircleCollider>(0.5F).setTrigger(true);
        auto& coinScript = coin.addComponent<RecordingScript>();

        GameObject& ball = fixture.test.spawn("Ball", {0.0F, 0.0F});
        static_cast<void>(ball.addComponent<Rigidbody>());
        static_cast<void>(ball.addComponent<CircleCollider>(0.5F));
        auto& ballScript = ball.addComponent<RecordingScript>();

        fixture.run(3.0F);

        CHECK(coinScript.triggerEnters == std::vector<std::string>{"Ball"});
        CHECK(ballScript.triggerEnters == std::vector<std::string>{"Coin"});
        CHECK_THAT(ball.getTransform().getWorldPosition().y, WithinAbs(9.5, 0.02)); // door de munt, op de vloer
    }

    TEST_CASE("Box2D + PhysicsSubsystem: een verplaatste muur staat ook in Box2D op de nieuwe plek",
              "[integration][physics][box2d]")
    {
        Box2DFixture fixture;
        fixture.run(frameTime);

        // De vloer wegzetten: de bal valt er dan langs.
        fixture.floor.getTransform().setLocalPosition({100.0F, 10.5F});
        GameObject& ball = fixture.test.spawn("Ball", {0.0F, 0.0F});
        static_cast<void>(ball.addComponent<Rigidbody>());
        static_cast<void>(ball.addComponent<CircleCollider>(0.5F));

        fixture.run(2.0F);

        CHECK(ball.getTransform().getWorldPosition().y > 11.0F);
    }

    TEST_CASE("Box2D + PhysicsSubsystem: na een rebuild draait de body door (B5)", "[integration][physics][box2d]")
    {
        // Zonder zwaartekracht, zodat alleen de draaisnelheid iets doet. De test houdt een pointer naar de
        // world, omdat Rigidbody (nog) geen draaisnelheid kan zetten.
        auto ownedWorld = std::make_unique<backends::Box2DPhysicsWorld>(Vector2{0.0F, 0.0F}, 4);
        backends::Box2DPhysicsWorld& world = *ownedWorld;
        PhysicsSubsystem physics{std::move(ownedWorld), frameTime};
        PhysicsTestScene test;
        GameObject& wheel = test.spawn("Wheel");
        static_cast<void>(wheel.addComponent<Rigidbody>());
        auto& circle = wheel.addComponent<CircleCollider>(0.5F);
        physics.update(frameTime, test.scene);

        const BodyHandle firstBody{.id = 0, .generation = 0}; // de eerste en enige body in deze world
        REQUIRE(world.isValid(firstBody));
        world.setAngularVelocity(firstBody, 2.0F);

        circle.setRadius(1.0F); // andere instelling: PhysicsSubsystem bouwt de body opnieuw op
        const float rotationBefore = wheel.getTransform().getWorldRotation();
        for (int frame = 0; frame < 30; ++frame) // een halve seconde
            physics.update(frameTime, test.scene);

        CHECK_FALSE(world.isValid(firstBody)); // echt opnieuw opgebouwd
        // 2 rad/s × 0,5 s = 1 rad gedraaid. Zonder overnemen van de draaisnelheid zou dit 0 zijn.
        CHECK_THAT(wheel.getTransform().getWorldRotation() - rotationBefore, WithinAbs(1.0, 0.05));
    }

    // ───────────────────────── Raycasts ─────────────────────────

    TEST_CASE("Box2D + PhysicsSubsystem: een raycast raakt echte GameObjects", "[integration][physics][box2d]")
    {
        Box2DFixture fixture;
        const auto castDown = [&fixture](Vector2 origin, std::uint32_t layerMask = ShapeDesc::allLayers)
        { return fixture.physics.raycast(origin, {0.0F, 1.0F}, 50.0F, layerMask, fixture.test.scene); };

        SECTION("Recht naar beneden: de vloer, met punt, normaal en afstand")
        {
            fixture.run(frameTime);

            const auto hit = castDown({0.0F, 0.0F});

            REQUIRE(hit.has_value());
            CHECK(hit->gameObject == &fixture.floor);
            CHECK(hit->collider == fixture.floor.getComponent<BoxCollider>());
            CHECK_THAT(hit->point.y, WithinAbs(10.0, 1.0e-3));  // bovenkant van de vloer
            CHECK_THAT(hit->normal.y, WithinAbs(-1.0, 1.0e-3)); // wijst omhoog, terug naar de straal
            CHECK_THAT(hit->distance, WithinAbs(10.0, 1.0e-3));
        }

        SECTION("De dichtstbijzijnde collider wint")
        {
            GameObject& crate = fixture.test.spawn("Crate", {0.0F, 5.0F});
            static_cast<void>(crate.addComponent<BoxCollider>(Vector2{2.0F, 2.0F}));
            fixture.run(frameTime);

            const auto hit = castDown({0.0F, 0.0F});

            REQUIRE(hit.has_value());
            CHECK(hit->gameObject == &crate);
            CHECK_THAT(hit->distance, WithinAbs(4.0, 1.0e-3));
        }

        SECTION("layerMask: alleen de gevraagde layers tellen")
        {
            GameObject& crate = fixture.test.spawn("Crate", {0.0F, 5.0F});
            auto& crateCollider = crate.addComponent<BoxCollider>(Vector2{2.0F, 2.0F});
            crateCollider.setLayer(3);
            fixture.run(frameTime);

            const auto onlyCrates = castDown({0.0F, 0.0F}, 1U << 3U);
            const auto allButCrates = castDown({0.0F, 0.0F}, ~(1U << 3U));

            REQUIRE(onlyCrates.has_value());
            CHECK(onlyCrates->gameObject == &crate);
            REQUIRE(allButCrates.has_value());
            CHECK(allButCrates->gameObject == &fixture.floor);
        }

        SECTION("Een trigger wordt ook geraakt")
        {
            GameObject& zone = fixture.test.spawn("Zone", {0.0F, 5.0F});
            auto& zoneCollider = zone.addComponent<BoxCollider>(Vector2{2.0F, 2.0F});
            zoneCollider.setTrigger(true);
            fixture.run(frameTime);

            const auto hit = castDown({0.0F, 0.0F});

            REQUIRE(hit.has_value());
            CHECK(hit->gameObject == &zone);
            CHECK(hit->collider->isTrigger());
        }

        SECTION("Vanaf het midden van een object: dat object zelf telt niet")
        {
            GameObject& ball = fixture.test.spawn("Ball", {0.0F, 5.0F});
            static_cast<void>(ball.addComponent<CircleCollider>(0.5F));
            fixture.run(frameTime);

            const auto hit = castDown(ball.getTransform().getWorldPosition());

            REQUIRE(hit.has_value());
            CHECK(hit->gameObject == &fixture.floor);
        }

        SECTION("Een vallende bal wordt gevonden waar hij nu is")
        {
            GameObject& ball = fixture.test.spawn("Ball", {0.0F, 0.0F});
            static_cast<void>(ball.addComponent<Rigidbody>());
            static_cast<void>(ball.addComponent<CircleCollider>(0.5F));
            fixture.run(0.5F); // valt ~1,2 units

            const float ballY = ball.getTransform().getWorldPosition().y;
            const auto hit =
                fixture.physics.raycast({-5.0F, ballY}, {1.0F, 0.0F}, 10.0F, ShapeDesc::allLayers, fixture.test.scene);

            REQUIRE(ballY > 1.0F);
            REQUIRE(hit.has_value());
            CHECK(hit->gameObject == &ball);
            CHECK_THAT(hit->point.x, WithinAbs(-0.5, 1.0e-2)); // linkerkant van de bal
        }

        SECTION("Niets in de weg: geen treffer")
        {
            fixture.run(frameTime);

            CHECK_FALSE(
                fixture.physics.raycast({0.0F, 0.0F}, {0.0F, -1.0F}, 50.0F, ShapeDesc::allLayers, fixture.test.scene)
                    .has_value());
        }
    }
} // namespace engine::subsystems::test
