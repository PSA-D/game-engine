#pragma once

namespace engine
{
    class Collider;
    class GameObject;

    // Wat een script te horen krijgt bij een botsing. Alleen geldig tijdens de callback.
    struct Collision
    {
        GameObject* other{nullptr};
        Collider* otherCollider{nullptr};
    };
} // namespace engine
