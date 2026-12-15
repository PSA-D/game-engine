#pragma once

#include "Collider.h"
#include "GameObject.h"

namespace engine
{
    class CircleCollider final : public Collider
    {
    public:
        explicit CircleCollider(GameObject& owner, float radius = 0.5F);
        [[nodiscard]] float getRadius() const noexcept;
        void setRadius(float newRadius);

    private:
        float radius;
    };
} // namespace engine
