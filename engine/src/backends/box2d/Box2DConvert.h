#pragma once

#include "utils/BodyType.h"
#include "utils/Vector2.h"

#include <box2d/math_functions.h>
#include <box2d/types.h>
#include <cstdint>

namespace engine::backends
{
    // Vertaalt tussen de types van de engine en die van Box2D. Interne header van de backend:
    // alleen bestanden in backends/box2d (en de tests daarvan) gebruiken hem.
    //
    // Lengtes worden niet omgerekend: Box2D krijgt engine-units. Rotaties zijn in de engine radialen (K5).
    class Box2DConvert final
    {
    public:
        Box2DConvert() = delete;

        [[nodiscard]] static b2Vec2 toB2Vec(Vector2 vector) noexcept;
        [[nodiscard]] static Vector2 toVector2(b2Vec2 vector) noexcept;

        // Rotatie in radialen naar een Box2D-rotatie en terug.
        // Wijkt af van het KD (toB2Rot(degrees) / toDegrees): de engine rekent overal in radialen (K5),
        // dus met graden zou elke rotatie twee keer omgerekend moeten worden.
        [[nodiscard]] static b2Rot toB2Rot(float radians) noexcept;
        [[nodiscard]] static float toRadians(b2Rot rotation) noexcept;

        [[nodiscard]] static b2BodyType toB2BodyType(BodyType type) noexcept;

        // layer wordt één bit (categorie), collidesWith is het masker van layers waarmee de shape botst.
        // Een layer buiten 0..31 wordt afgekapt (Collider staat dat niet toe).
        [[nodiscard]] static b2Filter toB2Filter(int layer, std::uint32_t collidesWith) noexcept;
    };
} // namespace engine::backends
