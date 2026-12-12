#pragma once

#include "utils/Vector2.h"

namespace engine
{
    class Collider;
    class GameObject;

    // Wat Physics::raycast teruggeeft als de straal iets raakt.
    // De pointers zijn geldig in het frame van de raycast; bewaar ze niet tot een volgend frame
    // (het object of de collider kan dan weg zijn).
    struct RaycastResult
    {
        GameObject* gameObject{nullptr}; // het object dat geraakt is
        Collider* collider{nullptr};     // de collider die geraakt is (een object kan er meer hebben)
        Vector2 point{};                 // waar de straal de collider raakt, in wereldcoördinaten
        Vector2 normal{};                // richting loodrecht op het oppervlak, naar de straal toe (lengte 1)
        float distance{0.0F};            // afstand van het beginpunt tot point
    };
} // namespace engine
