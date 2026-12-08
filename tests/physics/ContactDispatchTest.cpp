// Laag: UNIT. PhysicsSubsystem::dispatchContacts (stap 10): contact-events uit de world
// worden callbacks op de BehaviourScripts van beide objecten.

#include "subsystems/physics/PhysicsSubsystem.h"

#include "PhysicsTestScene.h"
#include "SpyPhysicsWorld.h"
#include "runtime/BehaviourScript.h"
#include "runtime/BoxCollider.h"
#include "runtime/CircleCollider.h"
#include "runtime/Collision.h"
#include "runtime/Rigidbody.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <memory>

namespace engine::subsystems::test
{
    namespace
    {
        constexpr float testStep{0.125F};

        // Houdt bij welke callbacks binnenkomen. Kan op verzoek iets "gemeens" doen in de callback.
        class RecordingScript final : public BehaviourScript
        {
        public:
            using BehaviourScript::BehaviourScript;

            int collisionEnters{0};
            int collisionExits{0};
            int triggerEnters{0};
            int triggerExits{0};
            const GameObject* lastOther{nullptr};
            const Collider* lastOtherCollider{nullptr};

            bool destroyOwnerOnEnter{false};
            bool removeOwnColliderOnEnter{false};

        protected:
            void onCollisionEnter(const Collision& collision) override
            {
                ++collisionEnters;
                lastOther = collision.other;
                lastOtherCollider = collision.otherCollider;
                if (destroyOwnerOnEnter)
                    getOwner().destroy();
                if (removeOwnColliderOnEnter)
                    static_cast<void>(getOwner().removeComponents<Collider>());
            }

            void onCollisionExit(const Collision& collision) override
            {
                ++collisionExits;
                lastOther = collision.other;
                lastOtherCollider = collision.otherCollider;
            }

            void onTriggerEnter(Collider& other) override
            {
                ++triggerEnters;
                lastOtherCollider = &other;
            }

            void onTriggerExit(Collider& other) override
            {
                ++triggerExits;
                lastOtherCollider = &other;
            }
        };

        // Twee objecten met elk een collider en een RecordingScript, al in de world gezet.
        struct ContactFixture
        {
            SpyPhysicsWorld::Calls calls;
            PhysicsSubsystem physics{std::make_unique<SpyPhysicsWorld>(calls), testStep};
            PhysicsTestScene test;

            GameObject& ball = test.spawn("Ball", {0.0F, 0.0F});
            GameObject& floor = test.spawn("Floor", {0.0F, 5.0F});
            CircleCollider& ballCollider = ball.addComponent<CircleCollider>();
            BoxCollider& floorCollider = floor.addComponent<BoxCollider>();
            RecordingScript& ballScript = ball.addComponent<RecordingScript>();
            RecordingScript& floorScript = floor.addComponent<RecordingScript>();

            ContactFixture()
            {
                static_cast<void>(ball.addComponent<Rigidbody>());
                frame();
            }

            void frame()
            {
                physics.update(testStep, test.scene);
            }

            // De shape-id van de (enige) vorm van een object, opgezocht via de plek van de body.
            [[nodiscard]] std::uint32_t shapeOf(const GameObject& gameObject) const
            {
                for (const auto& body : calls.bodies)
                {
                    if (body.alive && body.desc.position == gameObject.getTransform().getWorldPosition())
                        return body.shapeIds.at(0);
                }
                return ShapeHandle::invalidId;
            }

            // Laat de world bij de volgende update een contact tussen twee vormen melden.
            void report(ContactKind kind, std::uint32_t shapeA, std::uint32_t shapeB, bool trigger = false)
            {
                ContactEvent event;
                event.kind = kind;
                event.shapeA = ShapeHandle{.id = shapeA, .generation = 0};
                event.shapeB = ShapeHandle{.id = shapeB, .generation = 0};
                event.isTrigger = trigger;
                calls.contactsToReport.push_back(event);
            }
        };
    } // namespace

    TEST_CASE("dispatchContacts: een botsing geeft beide objecten een callback", "[unit][physics]")
    {
        ContactFixture fixture;

        SECTION("Begin → onCollisionEnter op beide, met het andere object")
        {
            fixture.report(ContactKind::Begin, fixture.shapeOf(fixture.ball), fixture.shapeOf(fixture.floor));
            fixture.frame();

            CHECK(fixture.ballScript.collisionEnters == 1);
            CHECK(fixture.ballScript.lastOther == &fixture.floor);
            CHECK(fixture.ballScript.lastOtherCollider == &fixture.floorCollider);

            CHECK(fixture.floorScript.collisionEnters == 1);
            CHECK(fixture.floorScript.lastOther == &fixture.ball);
            CHECK(fixture.floorScript.lastOtherCollider == &fixture.ballCollider);
        }

        SECTION("End → onCollisionExit op beide")
        {
            fixture.report(ContactKind::End, fixture.shapeOf(fixture.ball), fixture.shapeOf(fixture.floor));
            fixture.frame();

            CHECK(fixture.ballScript.collisionExits == 1);
            CHECK(fixture.floorScript.collisionExits == 1);
            CHECK(fixture.ballScript.collisionEnters == 0);
        }

        SECTION("Een contact wordt maar één keer gemeld")
        {
            fixture.report(ContactKind::Begin, fixture.shapeOf(fixture.ball), fixture.shapeOf(fixture.floor));
            fixture.frame();
            fixture.frame();

            CHECK(fixture.ballScript.collisionEnters == 1);
        }
    }

    TEST_CASE("dispatchContacts: een trigger geeft trigger-callbacks", "[unit][physics]")
    {
        ContactFixture fixture;

        fixture.report(ContactKind::Begin, fixture.shapeOf(fixture.ball), fixture.shapeOf(fixture.floor), true);
        fixture.frame();
        fixture.report(ContactKind::End, fixture.shapeOf(fixture.ball), fixture.shapeOf(fixture.floor), true);
        fixture.frame();

        CHECK(fixture.ballScript.triggerEnters == 1);
        CHECK(fixture.ballScript.triggerExits == 1);
        CHECK(fixture.ballScript.lastOtherCollider == &fixture.floorCollider);
        CHECK(fixture.floorScript.triggerEnters == 1);
        CHECK(fixture.floorScript.lastOtherCollider == &fixture.ballCollider);
        CHECK(fixture.ballScript.collisionEnters == 0);
    }

    TEST_CASE("dispatchContacts slaat ongeldige of uitgeschakelde gevallen over", "[unit][physics]")
    {
        ContactFixture fixture;

        SECTION("Een uitgeschakeld script krijgt niets, het andere wel")
        {
            fixture.ballScript.setEnabled(false);
            fixture.report(ContactKind::Begin, fixture.shapeOf(fixture.ball), fixture.shapeOf(fixture.floor));
            fixture.frame();

            CHECK(fixture.ballScript.collisionEnters == 0);
            CHECK(fixture.floorScript.collisionEnters == 1);
        }

        SECTION("Een onbekende shape: geen callback, geen crash")
        {
            fixture.report(ContactKind::Begin, 999, fixture.shapeOf(fixture.floor));
            CHECK_NOTHROW(fixture.frame());

            CHECK(fixture.floorScript.collisionEnters == 0);
        }

        SECTION("Een oude shape van een opnieuw opgebouwde body: geen callback")
        {
            const std::uint32_t oldShape = fixture.shapeOf(fixture.ball);
            fixture.ballCollider.setRadius(2.0F); // body wordt volgende frame opnieuw opgebouwd
            fixture.frame();

            fixture.report(ContactKind::Begin, oldShape, fixture.shapeOf(fixture.floor));
            fixture.frame();

            CHECK(fixture.floorScript.collisionEnters == 0);
        }
    }

    TEST_CASE("dispatchContacts is veilig als een callback de wereld verandert", "[unit][physics]")
    {
        ContactFixture fixture;

        SECTION("Script vernietigt zijn eigen object: het andere object krijgt nog steeds zijn callback")
        {
            fixture.ballScript.destroyOwnerOnEnter = true;
            fixture.report(ContactKind::Begin, fixture.shapeOf(fixture.ball), fixture.shapeOf(fixture.floor));
            CHECK_NOTHROW(fixture.frame());

            CHECK(fixture.ballScript.collisionEnters == 1);
            CHECK(fixture.floorScript.collisionEnters == 1);
        }

        SECTION("Script verwijdert zijn eigen collider: geen crash, de rest wordt overgeslagen")
        {
            fixture.ballScript.removeOwnColliderOnEnter = true;
            fixture.report(ContactKind::Begin, fixture.shapeOf(fixture.ball), fixture.shapeOf(fixture.floor));
            CHECK_NOTHROW(fixture.frame());

            CHECK(fixture.ballScript.collisionEnters == 1);
            // De vloer zou een Collision krijgen met een collider die niet meer bestaat: die slaan we over.
            CHECK(fixture.floorScript.collisionEnters == 0);

            CHECK_NOTHROW(fixture.frame()); // volgende frame: body opnieuw opgebouwd zonder vorm
        }
    }
} // namespace engine::subsystems::test
