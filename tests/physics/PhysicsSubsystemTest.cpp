// Laag: UNIT. PhysicsSubsystem met een SpyPhysicsWorld, zodat zichtbaar is hoe vaak de world wordt gestept.

#include "subsystems/physics/PhysicsSubsystem.h"

#include "SpyPhysicsWorld.h"
#include "runtime/Scene.h"
#include "subsystems/physics/NullPhysicsWorld.h"

#include <catch2/catch_test_macros.hpp>
#include <memory>

namespace engine::subsystems
{
    namespace
    {
        // Kleiner dan PhysicsSubsystem::maxAccumulatedTime (0.25), zodat er twee steps per frame passen.
        constexpr float testStep{0.125F};

        // Een PhysicsSubsystem met een spy-world. calls blijft van de test, het subsystem bezit de world.
        struct SpiedPhysics
        {
            test::SpyPhysicsWorld::Calls calls;
            PhysicsSubsystem physics{std::make_unique<test::SpyPhysicsWorld>(calls), testStep};
            Scene scene{1, "Physics"};
        };
    } // namespace

    TEST_CASE("PhysicsSubsystem stapt de world met de vaste tijdstap", "[unit][physics]")
    {
        SpiedPhysics spied;

        spied.physics.update(0.25F, spied.scene);

        REQUIRE(spied.calls.stepCount == 2);
        CHECK(spied.calls.stepDeltaTimes[0] == testStep);
        CHECK(spied.calls.stepDeltaTimes[1] == testStep);
    }

    TEST_CASE("PhysicsSubsystem stapt niet als het frame korter is dan de tijdstap", "[unit][physics]")
    {
        SpiedPhysics spied;

        spied.physics.update(0.0625F, spied.scene);

        CHECK(spied.calls.stepCount == 0);
    }

    TEST_CASE("PhysicsSubsystem spaart frametijd op over meerdere frames", "[unit][physics]")
    {
        SpiedPhysics spied;

        spied.physics.update(0.0625F, spied.scene);
        spied.physics.update(0.0625F, spied.scene);

        CHECK(spied.calls.stepCount == 1);
    }

    TEST_CASE("PhysicsSubsystem begrenst het aantal steps na een heel lang frame", "[unit][physics]")
    {
        SpiedPhysics spied;

        spied.physics.update(10.0F, spied.scene);

        // maxAccumulatedTime / step = 0.25 / 0.125 = 2
        CHECK(spied.calls.stepCount == 2);
    }

    TEST_CASE("PhysicsSubsystem geeft de zwaartekracht door aan de world", "[unit][physics]")
    {
        SpiedPhysics spied;

        spied.physics.setGravity({0.0F, 20.0F});

        CHECK(spied.calls.gravity == Vector2{0.0F, 20.0F});
        CHECK(spied.physics.getGravity() == Vector2{0.0F, 20.0F});
    }

    TEST_CASE("PhysicsSubsystem werkt zonder backend (nullptr valt terug op NullPhysicsWorld)", "[unit][physics]")
    {
        PhysicsSubsystem physics{nullptr, testStep};
        Scene scene{1, "Physics"};

        CHECK_NOTHROW(physics.update(1.0F, scene));

        physics.setGravity({1.0F, 2.0F});
        CHECK(physics.getGravity() == Vector2{1.0F, 2.0F});
    }

    TEST_CASE("PhysicsSubsystem werkt met een NullPhysicsWorld", "[unit][physics]")
    {
        PhysicsSubsystem physics{std::make_unique<NullPhysicsWorld>(), testStep};
        Scene scene{1, "Physics"};

        CHECK_NOTHROW(physics.update(0.5F, scene));
    }
} // namespace engine::subsystems
