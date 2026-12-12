#pragma once

#include "runtime/RaycastResult.h"
#include "utils/Vector2.h"

#include <cstdint>
#include <optional>

namespace engine
{
    // Facade voor de physics, zoals Physics in Unity.
    // De game praat alleen hiermee, nooit met het PhysicsSubsystem of de backend (Box2D).
    //
    // Voorbeeld in een BehaviourScript (y-as wijst naar beneden):
    //     const Vector2 position = getOwner().getTransform().getWorldPosition();
    //     if (const auto hit = Physics::raycast(position, {0.0F, 1.0F}, 1.0F))
    //         std::cout << "Grond onder me: " << hit->gameObject->getName() << '\n';
    class Physics
    {
    public:
        Physics() = delete;

        // Alle layers (bit n = layer n, zie Collider::setLayer).
        static constexpr std::uint32_t allLayers{0xFFFFFFFFU};

        // Schiet een straal vanaf origin in de richting direction (hoeft geen lengte 1 te hebben), tot maxDistance.
        // Geeft de dichtstbijzijnde collider in de actieve Region terug, of std::nullopt als er niets geraakt wordt.
        //
        // - layerMask: alleen colliders waarvan de layer-bit in het masker staat, bijv. (1U << 2) voor alleen layer 2.
        // - Triggers worden ook geraakt; kijk zo nodig naar result.collider->isTrigger().
        // - Begint de straal binnen een collider, dan telt die collider niet mee. Je kunt dus vanaf het midden
        //   van je eigen object schieten zonder jezelf te raken.
        // - De raycast ziet de wereld zoals na de laatste physics-update. Verplaats je in dit frame een Transform,
        //   dan telt dat pas na de volgende update.
        // - Ongeldige invoer (richting {0, 0}, maxDistance <= 0, NaN) geeft std::nullopt.
        //
        // Gooit std::logic_error als er geen engine draait.
        [[nodiscard]] static std::optional<RaycastResult> raycast(Vector2 origin,
                                                                  Vector2 direction,
                                                                  float maxDistance,
                                                                  std::uint32_t layerMask = allLayers);
    };
} // namespace engine
