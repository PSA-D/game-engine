// Laag: UNIT. Transform::setWorldPosition / setWorldRotation, met en zonder parent.

#include "runtime/GameObject.h"
#include "runtime/Region.h"
#include "runtime/Transform.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cmath>
#include <numbers>

namespace
{
    using Catch::Matchers::WithinAbs;

    constexpr double tolerance{1.0e-4};
    constexpr float halfPi{std::numbers::pi_v<float> / 2.0F};
    constexpr float quarterPi{std::numbers::pi_v<float> / 4.0F};
} // namespace

TEST_CASE("Transform::setWorldPosition zonder parent zet de lokale positie", "[unit][runtime]")
{
    engine::Region region;
    engine::Transform& transform = region.createGameObject().getTransform();

    transform.setWorldPosition({3.0F, -4.0F});

    CHECK(transform.getLocalPosition() == engine::Vector2{3.0F, -4.0F});
    CHECK(transform.getWorldPosition() == engine::Vector2{3.0F, -4.0F});
}

TEST_CASE("Transform::setWorldRotation zonder parent zet de lokale rotatie", "[unit][runtime]")
{
    engine::Region region;
    engine::Transform& transform = region.createGameObject().getTransform();

    transform.setWorldRotation(1.25F);

    CHECK(transform.getLocalRotation() == 1.25F);
}

TEST_CASE("Transform::setWorldPosition rekent terug naar lokaal bij een parent", "[unit][runtime]")
{
    engine::Region region;
    engine::GameObject& parent = region.createGameObject();
    engine::GameObject& child = region.createGameObject();
    REQUIRE(child.setParent(&parent, false));

    SECTION("Parent alleen verschoven")
    {
        parent.getTransform().setLocalPosition({100.0F, 50.0F});

        child.getTransform().setWorldPosition({110.0F, 60.0F});

        const engine::Vector2 local = child.getTransform().getLocalPosition();
        CHECK_THAT(local.x, WithinAbs(10.0, tolerance));
        CHECK_THAT(local.y, WithinAbs(10.0, tolerance));
    }

    SECTION("Parent verschoven en een kwartslag gedraaid")
    {
        parent.getTransform().setLocalPosition({10.0F, 0.0F});
        parent.getTransform().setLocalRotation(halfPi);

        child.getTransform().setWorldPosition({10.0F, 5.0F});

        // Een kwartslag draaien maakt van lokaal (5, 0) wereld (0, 5) ten opzichte van de parent.
        const engine::Vector2 local = child.getTransform().getLocalPosition();
        CHECK_THAT(local.x, WithinAbs(5.0, tolerance));
        CHECK_THAT(local.y, WithinAbs(0.0, tolerance));

        const engine::Vector2 world = child.getTransform().getWorldPosition();
        CHECK_THAT(world.x, WithinAbs(10.0, tolerance));
        CHECK_THAT(world.y, WithinAbs(5.0, tolerance));
    }

    SECTION("Parent geschaald")
    {
        parent.getTransform().setLocalScale({2.0F, 2.0F});

        child.getTransform().setWorldPosition({8.0F, 4.0F});

        const engine::Vector2 local = child.getTransform().getLocalPosition();
        CHECK_THAT(local.x, WithinAbs(4.0, tolerance));
        CHECK_THAT(local.y, WithinAbs(2.0, tolerance));
    }

    SECTION("Parent met scale 0: er verandert niets")
    {
        child.getTransform().setLocalPosition({1.0F, 2.0F});
        parent.getTransform().setLocalScale({0.0F, 0.0F});

        child.getTransform().setWorldPosition({8.0F, 4.0F});

        CHECK(child.getTransform().getLocalPosition() == engine::Vector2{1.0F, 2.0F});
    }

    SECTION("Kleinkind: werkt door meerdere parents heen")
    {
        engine::GameObject& grandchild = region.createGameObject();
        REQUIRE(grandchild.setParent(&child, false));
        parent.getTransform().setLocalPosition({100.0F, 0.0F});
        child.getTransform().setLocalPosition({10.0F, 0.0F});

        grandchild.getTransform().setWorldPosition({111.0F, 1.0F});

        const engine::Vector2 local = grandchild.getTransform().getLocalPosition();
        CHECK_THAT(local.x, WithinAbs(1.0, tolerance));
        CHECK_THAT(local.y, WithinAbs(1.0, tolerance));
    }
}

TEST_CASE("Transform::setWorldRotation rekent terug naar lokaal bij een parent", "[unit][runtime]")
{
    engine::Region region;
    engine::GameObject& parent = region.createGameObject();
    engine::GameObject& child = region.createGameObject();
    REQUIRE(child.setParent(&parent, false));
    engine::Transform& childTransform = child.getTransform();

    SECTION("Parent alleen gedraaid: de rotatie van de parent gaat eraf")
    {
        parent.getTransform().setLocalRotation(0.5F);

        childTransform.setWorldRotation(1.0F);

        CHECK_THAT(childTransform.getLocalRotation(), WithinAbs(0.5, tolerance));
        CHECK_THAT(childTransform.getWorldRotation(), WithinAbs(1.0, tolerance));
    }

    SECTION("Parent uniform geschaald: zelfde uitkomst als zonder scale")
    {
        parent.getTransform().setLocalRotation(0.5F);
        parent.getTransform().setLocalScale({3.0F, 3.0F});

        childTransform.setWorldRotation(1.0F);

        CHECK_THAT(childTransform.getLocalRotation(), WithinAbs(0.5, tolerance));
        CHECK_THAT(childTransform.getWorldRotation(), WithinAbs(1.0, tolerance));
    }

    SECTION("Parent niet-uniform geschaald: wereldrotatie komt toch uit")
    {
        // Bij scale {2, 1} wordt een hoek van 45 graden platter. Alleen aftrekken zou hier fout gaan.
        parent.getTransform().setLocalScale({2.0F, 1.0F});

        childTransform.setWorldRotation(quarterPi);

        CHECK_THAT(childTransform.getWorldRotation(), WithinAbs(quarterPi, tolerance));
        // Lokaal moet de richting (1/2, 1) zijn: de x-as wordt door de parent twee keer zo lang.
        CHECK_THAT(childTransform.getLocalRotation(), WithinAbs(std::atan2(1.0, 0.5), tolerance));
    }

    SECTION("Parent niet-uniform geschaald en gedraaid")
    {
        parent.getTransform().setLocalRotation(0.3F);
        parent.getTransform().setLocalScale({1.0F, 4.0F});

        childTransform.setWorldRotation(-2.0F);

        CHECK_THAT(childTransform.getWorldRotation(), WithinAbs(-2.0, tolerance));
    }

    SECTION("Parent gespiegeld (negatieve scale)")
    {
        parent.getTransform().setLocalScale({-1.0F, 1.0F});

        childTransform.setWorldRotation(0.25F);

        CHECK_THAT(childTransform.getWorldRotation(), WithinAbs(0.25, tolerance));
    }

    SECTION("Child zelf gespiegeld (negatieve x-scale)")
    {
        parent.getTransform().setLocalScale({2.0F, 1.0F});
        childTransform.setLocalScale({-1.0F, 1.0F});

        childTransform.setWorldRotation(1.0F);

        CHECK_THAT(childTransform.getWorldRotation(), WithinAbs(1.0, tolerance));
    }

    SECTION("Parent met scale 0: er verandert niets")
    {
        childTransform.setLocalRotation(0.75F);
        parent.getTransform().setLocalScale({0.0F, 0.0F});

        childTransform.setWorldRotation(1.0F);

        CHECK(childTransform.getLocalRotation() == 0.75F);
    }

    SECTION("Kleinkind: werkt door meerdere niet-uniform geschaalde parents heen")
    {
        engine::GameObject& grandchild = region.createGameObject();
        REQUIRE(grandchild.setParent(&child, false));
        parent.getTransform().setLocalScale({2.0F, 1.0F});
        parent.getTransform().setLocalRotation(0.4F);
        childTransform.setLocalScale({1.0F, 3.0F});
        childTransform.setLocalRotation(-0.2F);

        grandchild.getTransform().setWorldRotation(2.5F);

        CHECK_THAT(grandchild.getTransform().getWorldRotation(), WithinAbs(2.5, tolerance));
    }
}
