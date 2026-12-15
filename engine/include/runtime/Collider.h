#pragma once

#include "Component.h"
#include "utils/Vector2.h"

#include <cstdint>
#include <limits>

namespace engine
{
    // Basis voor alle botsvormen (Box, Circle, Polygon): de gedeelde botsinstellingen.
    // Abstract: alleen de subklassen kunnen worden toegevoegd. Elke setter verhoogt de revision (B5).
    class Collider : public Component
    {
    public:
        static constexpr std::uint8_t maxLayer{31};
        // collidesWith is een bitmasker: bit n aan = botst met layer n. Alle bits aan = botst met alles.
        // (0 zou betekenen: botst met niets, dan valt het object overal doorheen.)
        static constexpr std::uint32_t allLayers{std::numeric_limits<std::uint32_t>::max()};

        [[nodiscard]] bool isTrigger() const noexcept;
        void setTrigger(bool trigger) noexcept;
        [[nodiscard]] float getFriction() const noexcept;
        void setFriction(float newFriction); // >= 0
        [[nodiscard]] float getBounciness() const noexcept;
        void setBounciness(float newBounciness); // 0..1
        [[nodiscard]] std::uint8_t getLayer() const noexcept;
        void setLayer(std::uint8_t newLayer); // 0..maxLayer (bit in collidesWith)
        [[nodiscard]] std::uint32_t getCollidesWith() const noexcept;
        void setCollidesWith(std::uint32_t mask) noexcept;
        [[nodiscard]] const Vector2& getOffset() const noexcept;
        void setOffset(Vector2 newOffset) noexcept;
        [[nodiscard]] std::uint32_t getRevision() const noexcept;

    protected:
        explicit Collider(GameObject& owner) noexcept;
        void touch() noexcept
        {
            ++revision;
        }

    private:
        bool trigger{false};
        float friction{0.4F};
        float bounciness{0.0F};
        std::uint8_t layer{0};
        std::uint32_t collidesWith{allLayers}; // standaard: botst met alle layers
        Vector2 offset{};
        std::uint32_t revision{0};
    };
} // namespace engine
