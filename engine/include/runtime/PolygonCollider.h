#pragma once

#include "Collider.h"
#include "utils/Vector2.h"

#include <cstddef>
#include <vector>

namespace engine
{
    class PolygonCollider final : public Collider
    {
    public:
        static constexpr std::size_t minVertices{3};
        static constexpr std::size_t maxVertices{8}; // Box2D-limiet
        // Elk hoekpunt moet meer dan dit (in units) naast de lijn door zijn twee buren liggen. Box2D gooit
        // een punt dat dichterbij ligt weg (2 x linearSlop); bij een driehoek blijft er dan geen vorm over.
        static constexpr float minCornerOffset{0.01F};

        PolygonCollider(GameObject& ownerObject, std::vector<Vector2> newVertices);
        [[nodiscard]] const std::vector<Vector2>& getVertices() const noexcept;
        void setVertices(std::vector<Vector2> newVertices);

    private:
        std::vector<Vector2> vertices;
    };
} // namespace engine
