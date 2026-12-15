// Laag: UNIT. ShapeConversion: Collider → ShapeDesc, oppervlakte en massa → density.

#include "subsystems/physics/ShapeConversion.h"

#include "runtime/BoxCollider.h"
#include "runtime/CircleCollider.h"
#include "runtime/GameObject.h"
#include "runtime/PolygonCollider.h"
#include "runtime/Region.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace engine::subsystems
{
    namespace
    {
        using Catch::Matchers::WithinAbs;

        constexpr double tolerance{1.0e-5};

        ShapeDesc box(Vector2 size, bool trigger = false)
        {
            ShapeDesc desc;
            desc.type = ShapeType::Box;
            desc.size = size;
            desc.isTrigger = trigger;
            return desc;
        }

        // Een collider-soort die toShapeDesc niet kent.
        class UnknownCollider final : public Collider
        {
        public:
            explicit UnknownCollider(GameObject& ownerObject) noexcept
                : Collider(ownerObject)
            {
            }
        };
    } // namespace

    TEST_CASE("toShapeDesc zet de vorm van elke collider over", "[unit][physics]")
    {
        Region region;
        GameObject& gameObject = region.createGameObject();

        SECTION("BoxCollider → Box met size")
        {
            const ShapeDesc desc = toShapeDesc(gameObject.addComponent<BoxCollider>(Vector2{2.0F, 3.0F}));
            CHECK(desc.type == ShapeType::Box);
            CHECK(desc.size == Vector2{2.0F, 3.0F});
        }

        SECTION("CircleCollider → Circle met radius")
        {
            const ShapeDesc desc = toShapeDesc(gameObject.addComponent<CircleCollider>(1.5F));
            CHECK(desc.type == ShapeType::Circle);
            CHECK(desc.radius == 1.5F);
        }

        SECTION("PolygonCollider → Polygon met dezelfde punten")
        {
            const std::vector<Vector2> triangle{{0.0F, 0.0F}, {4.0F, 0.0F}, {0.0F, 3.0F}};
            const ShapeDesc desc = toShapeDesc(gameObject.addComponent<PolygonCollider>(triangle));
            CHECK(desc.type == ShapeType::Polygon);
            CHECK(desc.vertices == triangle);
        }

        SECTION("Onbekend Collider-type geeft een exception")
        {
            CHECK_THROWS_AS(toShapeDesc(gameObject.addComponent<UnknownCollider>()), std::invalid_argument);
        }
    }

    TEST_CASE("toShapeDesc zet de botsinstellingen over", "[unit][physics]")
    {
        Region region;
        auto& collider = region.createGameObject().addComponent<CircleCollider>();

        SECTION("Standaardwaarden")
        {
            const ShapeDesc desc = toShapeDesc(collider);
            CHECK(desc.offset == Vector2{});
            CHECK_FALSE(desc.isTrigger);
            CHECK(desc.layer == 0);
            CHECK(desc.collidesWith == ShapeDesc::allLayers);
            CHECK(desc.friction == ShapeDesc::defaultFriction);
            CHECK(desc.bounciness == 0.0F);
            CHECK(desc.density == 1.0F); // pas applyMass verandert de density
        }

        SECTION("Aangepaste waarden komen mee")
        {
            collider.setOffset({1.0F, -1.0F});
            collider.setTrigger(true);
            collider.setLayer(4);
            collider.setCollidesWith(0b0110U);
            collider.setFriction(0.9F);
            collider.setBounciness(0.7F);

            const ShapeDesc desc = toShapeDesc(collider);
            CHECK(desc.offset == Vector2{1.0F, -1.0F});
            CHECK(desc.isTrigger);
            CHECK(desc.layer == 4);
            CHECK(desc.collidesWith == 0b0110U);
            CHECK(desc.friction == 0.9F);
            CHECK(desc.bounciness == 0.7F);
        }
    }

    TEST_CASE("computeArea", "[unit][physics]")
    {
        SECTION("Box: breedte maal hoogte")
        {
            CHECK_THAT(computeArea(box({2.0F, 3.0F})), WithinAbs(6.0, tolerance));
        }

        SECTION("Circle: pi r kwadraat")
        {
            ShapeDesc circle;
            circle.type = ShapeType::Circle;
            circle.radius = 1.0F;
            CHECK_THAT(computeArea(circle), WithinAbs(std::numbers::pi, tolerance));
        }

        SECTION("Polygon: linksom en rechtsom geven dezelfde oppervlakte")
        {
            ShapeDesc polygon;
            polygon.type = ShapeType::Polygon;

            polygon.vertices = {{0.0F, 0.0F}, {4.0F, 0.0F}, {0.0F, 3.0F}};
            CHECK_THAT(computeArea(polygon), WithinAbs(6.0, tolerance));

            polygon.vertices = {{0.0F, 0.0F}, {0.0F, 3.0F}, {4.0F, 0.0F}};
            CHECK_THAT(computeArea(polygon), WithinAbs(6.0, tolerance));
        }
    }

    TEST_CASE("applyMass verdeelt de massa over de vormen", "[unit][physics]")
    {
        SECTION("Eén vorm: density = massa / oppervlakte")
        {
            std::vector<ShapeDesc> shapes{box({2.0F, 2.0F})};
            applyMass(shapes, 8.0F);
            CHECK_THAT(shapes[0].density, WithinAbs(2.0, tolerance));
        }

        SECTION("Twee vormen krijgen dezelfde density, samen de hele massa")
        {
            std::vector<ShapeDesc> shapes{box({1.0F, 1.0F}), box({1.0F, 3.0F})};
            applyMass(shapes, 8.0F);
            CHECK_THAT(shapes[0].density, WithinAbs(2.0, tolerance));
            CHECK_THAT(shapes[1].density, WithinAbs(2.0, tolerance));
        }

        SECTION("Een trigger krijgt density 0 en telt niet mee")
        {
            std::vector<ShapeDesc> shapes{box({2.0F, 2.0F}), box({10.0F, 10.0F}, true)};
            applyMass(shapes, 8.0F);
            CHECK_THAT(shapes[0].density, WithinAbs(2.0, tolerance));
            CHECK(shapes[1].density == 0.0F);
        }

        SECTION("Alleen triggers: niets te verdelen, geen deling door 0")
        {
            std::vector<ShapeDesc> shapes{box({1.0F, 1.0F}, true)};
            applyMass(shapes, 8.0F);
            CHECK(shapes[0].density == 0.0F);
        }

        SECTION("Geen vormen: geen crash")
        {
            std::vector<ShapeDesc> shapes;
            CHECK_NOTHROW(applyMass(shapes, 8.0F));
        }
    }
} // namespace engine::subsystems
