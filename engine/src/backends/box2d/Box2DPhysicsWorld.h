#pragma once

#include "subsystems/physics/IPhysicsWorld.h"
#include "subsystems/physics/PhysicsTypes.h"
#include "utils/Vector2.h"

#include <box2d/id.h>
#include <cstdint>
#include <optional>
#include <vector>

namespace engine::backends
{
    // Een plek in de tabel van Box2DPhysicsWorld voor één body. BodyHandle.id is de index in die tabel.
    // Een vrijgegeven slot kan opnieuw gebruikt worden en krijgt dan generation + 1,
    // zodat een oude handle herkenbaar is (en wordt genegeerd).
    struct BodySlot
    {
        b2BodyId bodyId{};
        std::uint32_t generation{0};
        bool inUse{false};
    };

    // Idem voor één shape. owner is de body waar de shape op zit.
    struct ShapeSlot
    {
        b2ShapeId shapeId{};
        subsystems::BodyHandle owner;
        std::uint32_t generation{0};
        bool inUse{false};
    };

    // De physicswereld die echt rekent, met Box2D. De rest van de engine praat er alleen via IPhysicsWorld mee;
    // alleen de composition root maakt hem aan.
    //
    // Ongeldige invoer (oude handle, NaN, maat <= 0, ...) wordt genegeerd of geeft een ongeldige handle terug.
    // Box2D zelf zou daar in een debug-build een assert op geven, dus dat vangen we hier af.
    //
    // Uitschakelen (setBodyEnabled false) haalt de body uit de simulatie; Box2D vergeet daarbij zijn snelheid.
    class Box2DPhysicsWorld final : public subsystems::IPhysicsWorld
    {
    public:
        // Gooit std::invalid_argument als substeps < 1 of de zwaartekracht geen eindig getal is.
        Box2DPhysicsWorld(Vector2 gravity, int substeps);
        ~Box2DPhysicsWorld() override; // ruimt de Box2D-world op (en daarmee alle bodies en shapes)

        Box2DPhysicsWorld(const Box2DPhysicsWorld&) = delete;
        auto operator=(const Box2DPhysicsWorld&) -> Box2DPhysicsWorld& = delete;
        Box2DPhysicsWorld(Box2DPhysicsWorld&&) = delete;
        auto operator=(Box2DPhysicsWorld&&) -> Box2DPhysicsWorld& = delete;

        void step(float deltaTime) override;
        void setGravity(Vector2 gravity) override;
        [[nodiscard]] Vector2 getGravity() const override;

        [[nodiscard]] subsystems::BodyHandle createBody(const subsystems::BodyDesc& desc) override;
        void destroyBody(subsystems::BodyHandle body) override;
        [[nodiscard]] bool isValid(subsystems::BodyHandle body) const override;
        void setBodyEnabled(subsystems::BodyHandle body, bool enabled) override;

        [[nodiscard]] subsystems::ShapeHandle addShape(subsystems::BodyHandle body,
                                                       const subsystems::ShapeDesc& shapeDesc) override;
        void removeShape(subsystems::ShapeHandle shape) override;

        [[nodiscard]] subsystems::BodyState getBodyState(subsystems::BodyHandle body) const override;
        void setBodyTransform(subsystems::BodyHandle body, Vector2 position, float rotation) override;
        void setVelocity(subsystems::BodyHandle body, Vector2 velocity) override;
        void setAngularVelocity(subsystems::BodyHandle body, float radiansPerSecond) override;
        void applyForce(subsystems::BodyHandle body, Vector2 force) override;
        void applyImpulse(subsystems::BodyHandle body, Vector2 impulse) override;

        [[nodiscard]] std::optional<subsystems::RaycastHit> raycast(Vector2 origin,
                                                                    Vector2 direction,
                                                                    float maxDistance,
                                                                    std::uint32_t layerMask) const override;
        [[nodiscard]] std::vector<subsystems::ContactEvent> pollContacts() override;

    private:
        // Haalt na elke step de contact- en sensor-events op. Box2D bewaart ze maar tot de volgende step.
        void collectContacts();

        // De Box2D-id achter een handle, of een null-id als de handle ongeldig of oud is.
        [[nodiscard]] b2BodyId resolveBody(subsystems::BodyHandle handle) const;
        [[nodiscard]] b2ShapeId resolveShape(subsystems::ShapeHandle handle) const;

        b2WorldId worldId{};
        int substeps;
        std::vector<BodySlot> bodies;
        std::vector<ShapeSlot> shapes;
        std::vector<subsystems::ContactEvent> pendingContacts;
    };
} // namespace engine::backends
