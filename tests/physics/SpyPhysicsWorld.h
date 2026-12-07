#pragma once

#include "subsystems/physics/IPhysicsWorld.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace engine::subsystems::test
{
    // Test-hulp: een physicswereld die niets simuleert, maar bijhoudt hoe hij wordt aangeroepen.
    // Zo is PhysicsSubsystem te testen zonder echte physics-backend.
    class SpyPhysicsWorld final : public IPhysicsWorld
    {
    public:
        // De test houdt een pointer naar deze tellers, omdat PhysicsSubsystem de world zelf bezit.
        struct Calls
        {
            int stepCount{0};
            std::vector<float> stepDeltaTimes;
            Vector2 gravity{};
        };

        explicit SpyPhysicsWorld(Calls& calls)
            : calls(calls)
        {
        }

        void step(float deltaTime) override
        {
            ++calls.stepCount;
            calls.stepDeltaTimes.push_back(deltaTime);
        }

        void setGravity(Vector2 gravity) override
        {
            calls.gravity = gravity;
        }

        [[nodiscard]] Vector2 getGravity() const override
        {
            return calls.gravity;
        }

        [[nodiscard]] BodyHandle createBody(const BodyDesc& /*desc*/) override
        {
            return BodyHandle{};
        }

        void destroyBody(BodyHandle /*body*/) override {}

        [[nodiscard]] bool isValid(BodyHandle /*body*/) const override
        {
            return false;
        }

        void setBodyEnabled(BodyHandle /*body*/, bool /*enabled*/) override {}

        [[nodiscard]] ShapeHandle addShape(BodyHandle /*body*/, const ShapeDesc& /*shapeDesc*/) override
        {
            return ShapeHandle{};
        }

        void removeShape(ShapeHandle /*shape*/) override {}

        [[nodiscard]] BodyState getBodyState(BodyHandle /*body*/) const override
        {
            return BodyState{};
        }

        void setBodyTransform(BodyHandle /*body*/, Vector2 /*position*/, float /*rotation*/) override {}

        void setVelocity(BodyHandle /*body*/, Vector2 /*velocity*/) override {}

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
        Calls& calls;
    };
} // namespace engine::subsystems::test
