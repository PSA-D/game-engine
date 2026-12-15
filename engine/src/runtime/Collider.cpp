#include "runtime/Collider.h"

#include <cmath>
#include <stdexcept>
#include <string>

namespace
{
    // Voor friction: mag 0 zijn, maar niet negatief (en geen NaN of oneindig).
    float requireNonNegative(float value, const char* what)
    {
        if (!(value >= 0.0F) || !std::isfinite(value))
            throw std::invalid_argument(std::string(what) + " mag niet negatief zijn");
        return value;
    }

    // Voor bounciness: tussen 0 en 1. NaN eerst apart afvangen: elke vergelijking met NaN is false,
    // dus "value < 0 || value > 1" alleen zou NaN doorlaten.
    float requireBetweenZeroAndOne(float value, const char* what)
    {
        if (std::isnan(value) || value < 0.0F || value > 1.0F)
            throw std::invalid_argument(std::string(what) + " moet tussen 0 en 1 liggen");
        return value;
    }
} // namespace

namespace engine
{
    bool Collider::isTrigger() const noexcept
    {
        return trigger;
    }
    void Collider::setTrigger(bool newTrigger) noexcept
    {
        this->trigger = newTrigger;
        touch();
    }

    float Collider::getFriction() const noexcept
    {
        return friction;
    }

    void Collider::setFriction(float newFriction)
    {
        friction = requireNonNegative(newFriction, "Collider::friction");
        touch();
    }

    float Collider::getBounciness() const noexcept
    {
        return bounciness;
    }

    void Collider::setBounciness(float newBounciness)
    {
        bounciness = requireBetweenZeroAndOne(newBounciness, "Collider::bounciness");
        touch();
    }

    std::uint8_t Collider::getLayer() const noexcept
    {
        return layer;
    }

    void Collider::setLayer(std::uint8_t newLayer)
    {
        if (newLayer > maxLayer)
            throw std::invalid_argument("Collider::layer moet tussen 0 en 31 liggen");
        layer = newLayer;
        touch();
    }

    std::uint32_t Collider::getCollidesWith() const noexcept
    {
        return collidesWith;
    }

    void Collider::setCollidesWith(std::uint32_t mask) noexcept
    {
        this->collidesWith = mask;
        touch();
    }

    const Vector2& Collider::getOffset() const noexcept
    {
        return offset;
    }

    void Collider::setOffset(Vector2 newOffset) noexcept
    {
        this->offset = newOffset;
        touch();
    }

    std::uint32_t Collider::getRevision() const noexcept
    {
        return revision;
    }

    Collider::Collider(GameObject& ownerObject) noexcept
        : Component(ownerObject)
    {
    }
} // namespace engine
