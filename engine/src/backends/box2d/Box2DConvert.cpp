#include "backends/box2d/Box2DConvert.h"

#include <algorithm>
#include <cmath>

namespace engine::backends
{
    namespace
    {
        constexpr int maxLayer{31};
    } // namespace

    b2Vec2 Box2DConvert::toB2Vec(Vector2 vector) noexcept
    {
        return b2Vec2{vector.x, vector.y};
    }

    Vector2 Box2DConvert::toVector2(b2Vec2 vector) noexcept
    {
        return Vector2{vector.x, vector.y};
    }

    // Bewust std::cos/std::sin/std::atan2 en niet b2MakeRot/b2Rot_GetAngle: die zijn snelle benaderingen
    // (tot ~0.0007 rad ernaast). Elke keer heen en terug zou de rotatie dan een beetje verschuiven.
    b2Rot Box2DConvert::toB2Rot(float radians) noexcept
    {
        return b2Rot{std::cos(radians), std::sin(radians)};
    }

    float Box2DConvert::toRadians(b2Rot rotation) noexcept
    {
        return std::atan2(rotation.s, rotation.c);
    }

    b2BodyType Box2DConvert::toB2BodyType(BodyType type) noexcept
    {
        switch (type)
        {
        case BodyType::Static:
            return b2_staticBody;
        case BodyType::Kinematic:
            return b2_kinematicBody;
        case BodyType::Dynamic:
            return b2_dynamicBody;
        }
        return b2_staticBody; // niet bereikbaar
    }

    b2Filter Box2DConvert::toB2Filter(int layer, std::uint32_t collidesWith) noexcept
    {
        b2Filter filter = b2DefaultFilter();
        filter.categoryBits = std::uint64_t{1} << std::clamp(layer, 0, maxLayer);
        filter.maskBits = collidesWith;
        return filter;
    }
} // namespace engine::backends
