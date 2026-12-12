#include "runtime/CircleCollider.h"

#include <cmath>
#include <stdexcept>

namespace
{
    float requirePositiveRadius(float radius)
    {
        const auto isPositive = [](float value) { return value > 0.0F && std::isfinite(value); };
        if (!isPositive(radius))
            throw std::invalid_argument("CircleCollider::radius: radius moet groter dan 0 zijn");
        return radius;
    }
} // namespace

namespace engine
{
    CircleCollider::CircleCollider(GameObject& owner, float radius)
        : Collider(owner)
        , radius(requirePositiveRadius(radius))
    {
    }

    float CircleCollider::getRadius() const noexcept
    {
        return radius;
    }

    void CircleCollider::setRadius(float newRadius)
    {
        radius = requirePositiveRadius(newRadius);
        touch();
    }
} // namespace engine
