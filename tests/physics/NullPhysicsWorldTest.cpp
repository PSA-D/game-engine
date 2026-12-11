// Laag: UNIT. NullPhysicsWorld simuleert niets, maar moet wel state bijhouden en oude handles negeren.

#include "subsystems/physics/NullPhysicsWorld.h"

#include <catch2/catch_test_macros.hpp>

namespace engine::subsystems
{
    TEST_CASE("NullPhysicsWorld geeft de ingestelde zwaartekracht terug", "[unit][physics]")
    {
        NullPhysicsWorld world;

        world.setGravity({0.0F, -5.0F});

        CHECK(world.getGravity() == Vector2{0.0F, -5.0F});
    }

    TEST_CASE("NullPhysicsWorld heeft standaard zwaartekracht naar beneden (y-as naar beneden)", "[unit][physics]")
    {
        const NullPhysicsWorld world;

        CHECK(world.getGravity().x == 0.0F);
        CHECK(world.getGravity().y > 0.0F);
    }

    TEST_CASE("NullPhysicsWorld: een nieuwe body is geldig en heeft positie en rotatie uit de BodyDesc",
              "[unit][physics]")
    {
        NullPhysicsWorld world;
        BodyDesc desc;
        desc.position = {3.0F, 4.0F};
        desc.rotation = 0.5F;

        const BodyHandle body = world.createBody(desc);
        const BodyState state = world.getBodyState(body);

        CHECK(world.isValid(body));
        CHECK(state.position == Vector2{3.0F, 4.0F});
        CHECK(state.rotation == 0.5F);
    }

    TEST_CASE("NullPhysicsWorld geeft elke body een eigen handle", "[unit][physics]")
    {
        NullPhysicsWorld world;

        const BodyHandle first = world.createBody({});
        const BodyHandle second = world.createBody({});

        CHECK_FALSE(first == second);
        CHECK(world.isValid(first));
        CHECK(world.isValid(second));
    }

    TEST_CASE("NullPhysicsWorld: een standaard BodyHandle is ongeldig", "[unit][physics]")
    {
        const NullPhysicsWorld world;

        CHECK_FALSE(world.isValid(BodyHandle{}));
    }

    TEST_CASE("NullPhysicsWorld: na destroyBody is de handle ongeldig", "[unit][physics]")
    {
        NullPhysicsWorld world;
        const BodyHandle body = world.createBody({});

        world.destroyBody(body);

        CHECK_FALSE(world.isValid(body));
    }

    TEST_CASE("NullPhysicsWorld negeert een oude handle zonder te crashen", "[unit][physics]")
    {
        NullPhysicsWorld world;
        BodyDesc desc;
        desc.position = {1.0F, 2.0F};
        const BodyHandle body = world.createBody(desc);
        world.destroyBody(body);

        CHECK_NOTHROW(world.setVelocity(body, {9.0F, 9.0F}));
        CHECK_NOTHROW(world.setAngularVelocity(body, 9.0F));
        CHECK_NOTHROW(world.setBodyTransform(body, {9.0F, 9.0F}, 1.0F));
        CHECK_NOTHROW(world.applyForce(body, {1.0F, 0.0F}));
        CHECK_NOTHROW(world.applyImpulse(body, {1.0F, 0.0F}));
        CHECK_NOTHROW(world.setBodyEnabled(body, false));
        CHECK_NOTHROW(world.destroyBody(body));

        // Een ongeldige handle geeft de standaard-state terug, niet de oude waarden.
        const BodyState state = world.getBodyState(body);
        CHECK(state.position == Vector2{});
        CHECK(state.linearVelocity == Vector2{});
        CHECK(state.angularVelocity == 0.0F);
    }

    TEST_CASE("NullPhysicsWorld: een andere body blijft geldig als er één wordt vernietigd", "[unit][physics]")
    {
        NullPhysicsWorld world;
        const BodyHandle kept = world.createBody({});
        const BodyHandle destroyed = world.createBody({});

        world.destroyBody(destroyed);

        CHECK(world.isValid(kept));
        CHECK_FALSE(world.isValid(destroyed));
    }

    TEST_CASE("NullPhysicsWorld: setBodyTransform en setVelocity zijn zichtbaar in getBodyState", "[unit][physics]")
    {
        NullPhysicsWorld world;
        const BodyHandle body = world.createBody({});

        world.setBodyTransform(body, {5.0F, 6.0F}, 0.25F);
        world.setVelocity(body, {1.0F, -1.0F});
        world.setAngularVelocity(body, 2.0F);
        const BodyState state = world.getBodyState(body);

        CHECK(state.position == Vector2{5.0F, 6.0F});
        CHECK(state.rotation == 0.25F);
        CHECK(state.linearVelocity == Vector2{1.0F, -1.0F});
        CHECK(state.angularVelocity == 2.0F);
    }

    TEST_CASE("NullPhysicsWorld: step verandert niets aan de state", "[unit][physics]")
    {
        NullPhysicsWorld world;
        const BodyHandle body = world.createBody({});
        world.setVelocity(body, {10.0F, 0.0F});

        world.step(1.0F);
        const BodyState state = world.getBodyState(body);

        CHECK(state.position == Vector2{});
        CHECK(state.linearVelocity == Vector2{10.0F, 0.0F});
    }

    TEST_CASE("NullPhysicsWorld: addShape geeft een geldige ShapeHandle voor een geldige body", "[unit][physics]")
    {
        NullPhysicsWorld world;
        const BodyHandle body = world.createBody({});

        const ShapeHandle first = world.addShape(body, {});
        const ShapeHandle second = world.addShape(body, {});

        CHECK(first.id != ShapeHandle::invalidId);
        CHECK_FALSE(first == second);
    }

    TEST_CASE("NullPhysicsWorld: addShape op een ongeldige body geeft een ongeldige ShapeHandle", "[unit][physics]")
    {
        NullPhysicsWorld world;
        const BodyHandle body = world.createBody({});
        world.destroyBody(body);

        const ShapeHandle shape = world.addShape(body, {});

        CHECK(shape.id == ShapeHandle::invalidId);
    }

    TEST_CASE("NullPhysicsWorld heeft geen contacten en raakt niets met een raycast", "[unit][physics]")
    {
        NullPhysicsWorld world;
        static_cast<void>(world.createBody({}));

        CHECK(world.pollContacts().empty());
        CHECK_FALSE(world.raycast({0.0F, 0.0F}, {1.0F, 0.0F}, 100.0F, 0xFFFFFFFFU).has_value());
    }
} // namespace engine::subsystems
