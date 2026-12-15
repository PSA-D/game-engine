#pragma once

#include "Component.h"
#include "utils/BodyType.h"
#include "utils/Vector2.h"

#include <cstdint>
#include <optional>

namespace engine
{
    struct RigidbodyCommands
    {
        Vector2 force{};
        Vector2 impulse{};
        std::optional<Vector2> velocity;
    };

    // Maakt een GameObject een bewegend physics-object.
    // De instellingen worden gelezen als de body gemaakt wordt. Elke setter verhoogt de revision,
    // waardoor PhysicsSubsystem de body opnieuw opbouwt (B5).
    class Rigidbody final : public Component
    {
    public:
        explicit Rigidbody(GameObject& owner, BodyType bodyType = BodyType::Dynamic) noexcept;

        [[nodiscard]] BodyType getBodyType() const noexcept;
        void setBodyType(BodyType type) noexcept;
        [[nodiscard]] float getMass() const noexcept;
        void setMass(float newMass);
        [[nodiscard]] float getGravityScale() const noexcept;
        void setGravityScale(float scale);
        [[nodiscard]] float getLinearDamping() const noexcept;
        void setLinearDamping(float damping);
        [[nodiscard]] float getAngularDamping() const noexcept;
        void setAngularDamping(float damping);
        [[nodiscard]] bool isFixedRotation() const noexcept;
        void setFixedRotation(bool fixed) noexcept;

        // Kracht die één frame lang werkt (de deltaTime van die update). Voor een blijvende kracht
        // (zoals een motor) elke frame opnieuw aanroepen; dat geeft hetzelfde resultaat bij elke framerate.
        void addForce(Vector2 force) noexcept;
        // Directe snelheidsverandering (massa × snelheid), bijv. voor een sprong.
        void addImpulse(Vector2 impulse) noexcept;
        void setVelocity(Vector2 newVelocity) noexcept;
        [[nodiscard]] Vector2 getVelocity() const noexcept;

        // Voor PhysicsSubsystem
        [[nodiscard]] RigidbodyCommands takePendingCommands() noexcept;
        void syncVelocity(Vector2 newVelocity) noexcept;
        [[nodiscard]] std::uint32_t getRevision() const noexcept;

    private:
        void touch() noexcept
        {
            ++revision;
        }

        BodyType bodyType;
        float mass{1.0F};
        float gravityScale{1.0F};
        float linearDamping{0.0F};
        float angularDamping{0.0F};
        bool fixedRotation{false};
        Vector2 velocity{};
        RigidbodyCommands pending;
        std::uint32_t revision{0};
    };
} // namespace engine
