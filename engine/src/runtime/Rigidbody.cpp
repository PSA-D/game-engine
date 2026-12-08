#include "runtime/Rigidbody.h"

#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

namespace
{
    // Voor massa: moet groter dan 0 zijn
    float requirePositive(float value, const char* what)
    {
        if (!(value > 0.0F) || !std::isfinite(value))
            throw std::invalid_argument(std::string(what) + " moet groter dan 0 zijn");
        return value;
    }

    // Voor damping: mag 0 zijn, maar niet negatief
    float requireNonNegative(float value, const char* what)
    {
        if (!(value >= 0.0F) || !std::isfinite(value))
            throw std::invalid_argument(std::string(what) + " mag niet negatief zijn");
        return value;
    }

    // Voor gravityScale: elk getal mag (ook 0 of negatief)
    float requireFinite(float value, const char* what)
    {
        if (!std::isfinite(value))
            throw std::invalid_argument(std::string(what) + " moet een eindig getal zijn");
        return value;
    }
} // namespace

namespace engine
{
    Rigidbody::Rigidbody(GameObject& ownerObject, BodyType type) noexcept
        : Component(ownerObject)
        , bodyType(type)
    {
    }

    BodyType Rigidbody::getBodyType() const noexcept
    {
        return bodyType;
    }

    void Rigidbody::setBodyType(BodyType type) noexcept
    {
        this->bodyType = type;
        touch();
    }

    float Rigidbody::getMass() const noexcept
    {
        return mass;
    }

    void Rigidbody::setMass(float newMass)
    {
        mass = requirePositive(newMass, "Rigidbody::mass");
        touch();
    }

    float Rigidbody::getGravityScale() const noexcept
    {
        return gravityScale;
    }

    void Rigidbody::setGravityScale(float scale)
    {
        gravityScale = requireFinite(scale, "Rigidbody::gravityScale");
        touch();
    }

    float Rigidbody::getLinearDamping() const noexcept
    {
        return linearDamping;
    }

    void Rigidbody::setLinearDamping(float damping)
    {
        linearDamping = requireNonNegative(damping, "Rigidbody::linearDamping");
        touch();
    }

    float Rigidbody::getAngularDamping() const noexcept
    {
        return angularDamping;
    }

    void Rigidbody::setAngularDamping(float damping)
    {
        angularDamping = requireNonNegative(damping, "Rigidbody::angularDamping");
        touch();
    }

    bool Rigidbody::isFixedRotation() const noexcept
    {
        return fixedRotation;
    }

    void Rigidbody::setFixedRotation(bool fixed) noexcept
    {
        fixedRotation = fixed;
        touch();
    }

    void Rigidbody::addForce(Vector2 force) noexcept
    {
        pending.force.x += force.x;
        pending.force.y += force.y;
    }

    void Rigidbody::addImpulse(Vector2 impulse) noexcept
    {
        pending.impulse.x += impulse.x;
        pending.impulse.y += impulse.y;
    }

    void Rigidbody::setVelocity(Vector2 newVelocity) noexcept
    {
        velocity = newVelocity;
        pending.velocity = newVelocity;
    }

    Vector2 Rigidbody::getVelocity() const noexcept
    {
        return velocity;
    }

    RigidbodyCommands Rigidbody::takePendingCommands() noexcept
    {
        return std::exchange(pending, RigidbodyCommands{});
    }

    void Rigidbody::syncVelocity(Vector2 newVelocity) noexcept
    {
        velocity = newVelocity;
    }

    std::uint32_t Rigidbody::getRevision() const noexcept
    {
        return revision;
    }
} // namespace engine

