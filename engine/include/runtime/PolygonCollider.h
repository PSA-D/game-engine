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

        PolygonCollider(GameObject& ownerObject, std::vector<Vector2> newVertices);
        [[nodiscard]] const std::vector<Vector2>& getVertices() const noexcept;
        void setVertices(std::vector<Vector2> newVertices);

    private:
        std::vector<Vector2> vertices;
    };
} // namespace engine
