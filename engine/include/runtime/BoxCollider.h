#pragma once

#include "Collider.h"
#include "GameObject.h"
#include "utils/Vector2.h"

namespace engine
{
    class BoxCollider final : public Collider
    {
    public:
        explicit BoxCollider(GameObject& owner, Vector2 size = {1.0F, 1.0F});
        [[nodiscard]] const Vector2& getSize() const noexcept;
        void setSize(Vector2 newSize);

    private:
        Vector2 size;
    };

} // namespace engine
