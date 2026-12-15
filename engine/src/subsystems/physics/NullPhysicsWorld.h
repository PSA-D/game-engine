#pragma once

#include "IPhysicsWorld.h"
#include "PhysicsTypes.h"
#include "utils/Vector2.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace engine::subsystems
{
    // Een physicswereld zonder simulatie: wordt gebruikt als er geen physics-backend actief is, en in tests.
    // Onthoudt wel de state van bodies, zodat getters teruggeven wat er is ingesteld.
    //
    // Handles: elke createBody krijgt een nieuw slot met generation 0. destroyBody verhoogt de generation,
    // waardoor oude handles ongeldig worden. Slots worden niet hergebruikt.
    class NullPhysicsWorld final : public IPhysicsWorld
    {
    public:
        // y-as naar beneden, zoals schermcoördinaten.
        static constexpr Vector2 defaultGravity{0.0F, 9.81F};

        void step(float /*deltaTime*/) override {} // simuleert niets
        void setGravity(Vector2 newGravity) override
        {
            gravity = newGravity;
        }
        [[nodiscard]] Vector2 getGravity() const override
        {
            return gravity;
        }

        [[nodiscard]] BodyHandle createBody(const BodyDesc& desc) override;
        void destroyBody(BodyHandle body) override;
        [[nodiscard]] bool isValid(BodyHandle body) const override;
        void setBodyEnabled(BodyHandle /*body*/, bool /*enabled*/) override {}

        [[nodiscard]] ShapeHandle addShape(BodyHandle body, const ShapeDesc& desc) override;
        void removeShape(ShapeHandle /*shape*/) override {}

        [[nodiscard]] BodyState getBodyState(BodyHandle body) const override;
        void setBodyTransform(BodyHandle body, Vector2 position, float rotation) override;
        void setVelocity(BodyHandle body, Vector2 velocity) override;
        void setAngularVelocity(BodyHandle body, float radiansPerSecond) override;
        void applyForce(BodyHandle /*body*/, Vector2 /*force*/) override {}
        void applyImpulse(BodyHandle /*body*/, Vector2 /*impulse*/) override {}

        [[nodiscard]] std::optional<RaycastHit> raycast(Vector2 /*origin*/,
                                                        Vector2 /*direction*/,
                                                        float /*maxDistance*/,
                                                        std::uint32_t /*layerMask*/) const override
        {
            return std::nullopt;
        }
        [[nodiscard]] std::vector<ContactEvent> pollContacts() override
        {
            return {};
        }

    private:
        Vector2 gravity{defaultGravity};
        std::vector<BodyState> states;
        std::vector<std::uint32_t> generations;
        std::uint32_t nextShapeId{0};
    };
} // namespace engine::subsystems

