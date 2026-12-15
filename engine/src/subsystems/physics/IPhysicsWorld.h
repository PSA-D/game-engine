#pragma once

#include "PhysicsTypes.h"
#include "utils/Vector2.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace engine::subsystems
{
    // De physicswereld achter PhysicsSubsystem. Elke backend (Box2D, Null, ...) is een eigen implementatie,
    // zodat de rest van de engine niet weet welke library er rekent.
    //
    // Contract:
    // - Lengtes in engine-units, rotaties in radialen.
    // - Een ongeldige of oude handle wordt genegeerd: geen crash, geen exception.
    //   Getters geven dan een standaardwaarde terug. Gebruik isValid() om te controleren.
    // - pollContacts() geeft de events sinds de vorige aanroep en leegt daarna de lijst.
    //
    // Eigenaarschap: PhysicsSubsystem bezit de world (unique_ptr).
    class IPhysicsWorld
    {
    public:
        IPhysicsWorld() = default;
        virtual ~IPhysicsWorld() = default;
        IPhysicsWorld(const IPhysicsWorld&) = delete;
        auto operator=(const IPhysicsWorld&) -> IPhysicsWorld& = delete;
        IPhysicsWorld(IPhysicsWorld&&) = delete;
        auto operator=(IPhysicsWorld&&) -> IPhysicsWorld& = delete;

        virtual void step(float deltaTime) = 0;
        virtual void setGravity(Vector2 gravity) = 0;
        [[nodiscard]] virtual Vector2 getGravity() const = 0;

        [[nodiscard]] virtual BodyHandle createBody(const BodyDesc& desc) = 0;
        virtual void destroyBody(BodyHandle body) = 0;
        [[nodiscard]] virtual bool isValid(BodyHandle body) const = 0;
        virtual void setBodyEnabled(BodyHandle body, bool enabled) = 0;

        [[nodiscard]] virtual ShapeHandle addShape(BodyHandle body, const ShapeDesc& shapeDesc) = 0;
        virtual void removeShape(ShapeHandle shape) = 0;

        [[nodiscard]] virtual BodyState getBodyState(BodyHandle body) const = 0;
        virtual void setBodyTransform(BodyHandle body, Vector2 position, float rotation) = 0;
        virtual void setVelocity(BodyHandle body, Vector2 velocity) = 0;
        virtual void setAngularVelocity(BodyHandle body, float radiansPerSecond) = 0;
        virtual void applyForce(BodyHandle body, Vector2 force) = 0;
        virtual void applyImpulse(BodyHandle body, Vector2 impulse) = 0;

        [[nodiscard]] virtual std::optional<RaycastHit> raycast(Vector2 origin,
                                                                Vector2 direction,
                                                                float maxDistance,
                                                                std::uint32_t layerMask) const = 0;
        [[nodiscard]] virtual std::vector<ContactEvent> pollContacts() = 0;
    };
} // namespace engine::subsystems

