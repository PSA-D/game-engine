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
} // namespace engine::subsystems::test
