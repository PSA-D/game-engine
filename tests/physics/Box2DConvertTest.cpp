// Laag: UNIT. Box2DConvert: de vertaling tussen engine-types en Box2D-types.
// Het omzetten van BodyDesc/ShapeDesc naar Box2D wordt getest via Box2DPhysicsWorldTest.

#include "backends/box2d/Box2DConvert.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstdint>
#include <numbers>

namespace engine::backends
{
    namespace
    {
        using Catch::Matchers::WithinAbs;

        constexpr double tolerance{1.0e-5};
    } // namespace

    TEST_CASE("Box2DConvert: vectoren en rotaties heen en terug", "[unit][physics][box2d]")
    {
        const b2Vec2 converted = Box2DConvert::toB2Vec({1.5F, -2.0F});
        CHECK(converted.x == 1.5F);
        CHECK(converted.y == -2.0F);
        CHECK(Box2DConvert::toVector2(converted) == Vector2{1.5F, -2.0F});

        const float quarterTurn = std::numbers::pi_v<float> / 2.0F;
        CHECK_THAT(Box2DConvert::toRadians(Box2DConvert::toB2Rot(quarterTurn)), WithinAbs(quarterTurn, tolerance));
        CHECK_THAT(Box2DConvert::toRadians(Box2DConvert::toB2Rot(-1.0F)), WithinAbs(-1.0, tolerance));
    }

    TEST_CASE("Box2DConvert: bodytypes", "[unit][physics][box2d]")
    {
        CHECK(Box2DConvert::toB2BodyType(BodyType::Static) == b2_staticBody);
        CHECK(Box2DConvert::toB2BodyType(BodyType::Kinematic) == b2_kinematicBody);
        CHECK(Box2DConvert::toB2BodyType(BodyType::Dynamic) == b2_dynamicBody);
    }

    TEST_CASE("Box2DConvert: layer en collidesWith worden een Box2D-filter", "[unit][physics][box2d]")
    {
        const b2Filter filter = Box2DConvert::toB2Filter(3, 0b0110U);
        CHECK(filter.categoryBits == 0b1000U);
        CHECK(filter.maskBits == 0b0110U);

        CHECK(Box2DConvert::toB2Filter(0, 0).categoryBits == 1U);
        CHECK(Box2DConvert::toB2Filter(200, 0).categoryBits == (std::uint64_t{1} << 31U)); // afgekapt op 31
        CHECK(Box2DConvert::toB2Filter(-5, 0).categoryBits == 1U);                         // afgekapt op 0
    }
} // namespace engine::backends
