#include "runtime/BoxCollider.h"

#include <cmath>
#include <stdexcept>

namespace
{
    engine::Vector2 requirePositiveSize(engine::Vector2 size)
    {
        const auto isPositive = [](float value) { return value > 0.0F && std::isfinite(value); };
        if (!isPositive(size.x) || !isPositive(size.y))
            throw std::invalid_argument("BoxCollider::size: breedte en hoogte moeten groter dan 0 zijn");
        return size;
    }
} // namespace

namespace engine
{
    BoxCollider::BoxCollider(GameObject& owner, Vector2 size)
        : Collider(owner)
        , size(requirePositiveSize(size))
    {
    }

    const Vector2& BoxCollider::getSize() const noexcept
    {
        return size;
    }

    void BoxCollider::setSize(Vector2 newSize)
    {
        size = requirePositiveSize(newSize);
        touch();
    }
} // namespace engine
