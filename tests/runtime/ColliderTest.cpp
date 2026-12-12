// Laag: UNIT. Collider-basis en de drie vormen: standaardwaarden, controles en revision.

#include "runtime/Collider.h"

#include "runtime/BoxCollider.h"
#include "runtime/CircleCollider.h"
#include "runtime/GameObject.h"
#include "runtime/PolygonCollider.h"
#include "runtime/Region.h"

#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace
{
    constexpr float notANumber{std::numeric_limits<float>::quiet_NaN()};
    constexpr float infinite{std::numeric_limits<float>::infinity()};

    // Driehoek linksom en rechtsom, en een vierkant.
    const std::vector<engine::Vector2> triangleCounterClockwise{{0.0F, 0.0F}, {4.0F, 0.0F}, {0.0F, 3.0F}};
    const std::vector<engine::Vector2> triangleClockwise{{0.0F, 0.0F}, {0.0F, 3.0F}, {4.0F, 0.0F}};
    const std::vector<engine::Vector2> square{{0.0F, 0.0F}, {2.0F, 0.0F}, {2.0F, 2.0F}, {0.0F, 2.0F}};

    // Een regelmatige veelhoek met count punten op een cirkel met straal 1.
    std::vector<engine::Vector2> regularPolygon(std::size_t count)
    {
        std::vector<engine::Vector2> points;
        for (std::size_t i = 0; i < count; ++i)
        {
            const float angle = 2.0F * std::numbers::pi_v<float> * static_cast<float>(i) / static_cast<float>(count);
            points.push_back({std::cos(angle), std::sin(angle)});
        }
        return points;
    }
} // namespace

// Collider zelf kan niet gemaakt worden: de constructor is protected.
static_assert(!std::is_constructible_v<engine::Collider, engine::GameObject&>);

TEST_CASE("Colliders kunnen aan een GameObject worden toegevoegd", "[unit][runtime][physics]")
{
    engine::Region region;
    engine::GameObject& gameObject = region.createGameObject();

    SECTION("getComponent<Collider> vindt elke soort collider")
    {
        auto& circle = gameObject.addComponent<engine::CircleCollider>();

        CHECK(&circle.getOwner() == &gameObject);
        CHECK(gameObject.getComponent<engine::Collider>() == &circle);
    }

    SECTION("Meerdere colliders op één object")
    {
        static_cast<void>(gameObject.addComponent<engine::BoxCollider>());
        static_cast<void>(gameObject.addComponent<engine::PolygonCollider>(square));

        CHECK(gameObject.getComponents<engine::Collider>().size() == 2);
    }

    SECTION("Standaardwaarden van de basis")
    {
        const auto& collider = gameObject.addComponent<engine::CircleCollider>();

        CHECK_FALSE(collider.isTrigger());
        CHECK(collider.getFriction() == 0.4F);
        CHECK(collider.getBounciness() == 0.0F);
        CHECK(collider.getLayer() == 0);
        CHECK(collider.getCollidesWith() == engine::Collider::allLayers);
        STATIC_REQUIRE(engine::Collider::allLayers == 0xFFFFFFFFU); // alle 32 bits aan
        CHECK(collider.getOffset() == engine::Vector2{});
        CHECK(collider.getRevision() == 0);
    }
}

TEST_CASE("Collider-setters slaan de waarde op en verhogen de revision", "[unit][runtime][physics]")
{
    engine::Region region;
    auto& collider = region.createGameObject().addComponent<engine::BoxCollider>();

    collider.setTrigger(true);
    CHECK(collider.isTrigger());
    CHECK(collider.getRevision() == 1);

    collider.setFriction(0.8F);
    CHECK(collider.getFriction() == 0.8F);
    CHECK(collider.getRevision() == 2);

    collider.setBounciness(0.5F);
    CHECK(collider.getBounciness() == 0.5F);
    CHECK(collider.getRevision() == 3);

    collider.setLayer(3);
    CHECK(collider.getLayer() == 3);
    CHECK(collider.getRevision() == 4);

    collider.setCollidesWith(0b1010U);
    CHECK(collider.getCollidesWith() == 0b1010U);
    CHECK(collider.getRevision() == 5);

    collider.setOffset({1.0F, -2.0F});
    CHECK(collider.getOffset() == engine::Vector2{1.0F, -2.0F});
    CHECK(collider.getRevision() == 6);
}

TEST_CASE("Collider keurt ongeldige instellingen af", "[unit][runtime][physics]")
{
    engine::Region region;
    auto& collider = region.createGameObject().addComponent<engine::CircleCollider>();

    SECTION("Friction mag 0 zijn, maar niet negatief")
    {
        CHECK_NOTHROW(collider.setFriction(0.0F));
        CHECK_THROWS_AS(collider.setFriction(-0.1F), std::invalid_argument);
        CHECK_THROWS_AS(collider.setFriction(notANumber), std::invalid_argument);
        CHECK_THROWS_AS(collider.setFriction(infinite), std::invalid_argument);
        CHECK(collider.getFriction() == 0.0F);
    }

    SECTION("Bounciness ligt tussen 0 en 1")
    {
        CHECK_NOTHROW(collider.setBounciness(0.0F));
        CHECK_NOTHROW(collider.setBounciness(1.0F));
        CHECK_THROWS_AS(collider.setBounciness(-0.1F), std::invalid_argument);
        CHECK_THROWS_AS(collider.setBounciness(1.1F), std::invalid_argument);
        CHECK_THROWS_AS(collider.setBounciness(notANumber), std::invalid_argument);
        CHECK(collider.getBounciness() == 1.0F);
    }

    SECTION("Layer ligt tussen 0 en maxLayer")
    {
        CHECK_NOTHROW(collider.setLayer(engine::Collider::maxLayer));
        CHECK_THROWS_AS(collider.setLayer(engine::Collider::maxLayer + 1), std::invalid_argument);
        CHECK(collider.getLayer() == engine::Collider::maxLayer);
    }

    SECTION("Een afgekeurde waarde verhoogt de revision niet")
    {
        CHECK_THROWS(collider.setFriction(-1.0F));
        CHECK_THROWS(collider.setBounciness(2.0F));
        CHECK_THROWS(collider.setLayer(200));
        CHECK(collider.getRevision() == 0);
    }
}

TEST_CASE("BoxCollider", "[unit][runtime][physics]")
{
    engine::Region region;
    engine::GameObject& gameObject = region.createGameObject();

    SECTION("Standaard 1 bij 1, of een eigen maat")
    {
        CHECK(gameObject.addComponent<engine::BoxCollider>().getSize() == engine::Vector2{1.0F, 1.0F});
        CHECK(gameObject.addComponent<engine::BoxCollider>(engine::Vector2{2.0F, 3.0F}).getSize() ==
              engine::Vector2{2.0F, 3.0F});
    }

    SECTION("Ongeldige maat bij het toevoegen geeft een exception en geen component")
    {
        CHECK_THROWS_AS(gameObject.addComponent<engine::BoxCollider>(engine::Vector2{0.0F, 1.0F}),
                        std::invalid_argument);
        CHECK_THROWS_AS(gameObject.addComponent<engine::BoxCollider>(engine::Vector2{1.0F, -1.0F}),
                        std::invalid_argument);
        CHECK_FALSE(gameObject.hasComponent<engine::BoxCollider>());
    }

    SECTION("setSize: geldig verhoogt de revision, ongeldig laat alles staan")
    {
        auto& box = gameObject.addComponent<engine::BoxCollider>();

        box.setSize({4.0F, 0.5F});
        CHECK(box.getSize() == engine::Vector2{4.0F, 0.5F});
        CHECK(box.getRevision() == 1);

        CHECK_THROWS_AS(box.setSize({0.0F, 1.0F}), std::invalid_argument);
        CHECK_THROWS_AS(box.setSize({notANumber, 1.0F}), std::invalid_argument);
        CHECK_THROWS_AS(box.setSize({1.0F, infinite}), std::invalid_argument);
        CHECK(box.getSize() == engine::Vector2{4.0F, 0.5F});
        CHECK(box.getRevision() == 1);
    }
}

TEST_CASE("CircleCollider", "[unit][runtime][physics]")
{
    engine::Region region;
    engine::GameObject& gameObject = region.createGameObject();

    SECTION("Standaard radius 0.5, of een eigen radius")
    {
        CHECK(gameObject.addComponent<engine::CircleCollider>().getRadius() == 0.5F);
        CHECK(gameObject.addComponent<engine::CircleCollider>(2.0F).getRadius() == 2.0F);
    }

    SECTION("Ongeldige radius bij het toevoegen geeft een exception")
    {
        CHECK_THROWS_AS(gameObject.addComponent<engine::CircleCollider>(0.0F), std::invalid_argument);
        CHECK_THROWS_AS(gameObject.addComponent<engine::CircleCollider>(-1.0F), std::invalid_argument);
        CHECK_FALSE(gameObject.hasComponent<engine::CircleCollider>());
    }

    SECTION("setRadius: geldig verhoogt de revision, ongeldig laat alles staan")
    {
        auto& circle = gameObject.addComponent<engine::CircleCollider>();

        circle.setRadius(3.0F);
        CHECK(circle.getRadius() == 3.0F);
        CHECK(circle.getRevision() == 1);

        CHECK_THROWS_AS(circle.setRadius(0.0F), std::invalid_argument);
        CHECK_THROWS_AS(circle.setRadius(notANumber), std::invalid_argument);
        CHECK_THROWS_AS(circle.setRadius(infinite), std::invalid_argument);
        CHECK(circle.getRadius() == 3.0F);
        CHECK(circle.getRevision() == 1);
    }
}

TEST_CASE("PolygonCollider accepteert geldige vormen", "[unit][runtime][physics]")
{
    engine::Region region;
    engine::GameObject& gameObject = region.createGameObject();

    SECTION("Driehoek linksom")
    {
        CHECK(gameObject.addComponent<engine::PolygonCollider>(triangleCounterClockwise).getVertices() ==
              triangleCounterClockwise);
    }

    SECTION("Driehoek rechtsom")
    {
        CHECK_NOTHROW(gameObject.addComponent<engine::PolygonCollider>(triangleClockwise));
    }

    SECTION("Vierkant")
    {
        CHECK(gameObject.addComponent<engine::PolygonCollider>(square).getVertices().size() == 4);
    }

    SECTION("Het maximum van 8 punten")
    {
        CHECK(gameObject.addComponent<engine::PolygonCollider>(regularPolygon(engine::PolygonCollider::maxVertices))
                  .getVertices()
                  .size() == engine::PolygonCollider::maxVertices);
    }
}

TEST_CASE("PolygonCollider: de grens voor bijna plat hangt af van de afstand, niet van de grootte",
          "[unit][runtime][physics]")
{
    engine::Region region;
    engine::GameObject& gameObject = region.createGameObject();
    const auto isAccepted = [&gameObject](std::vector<engine::Vector2> points)
    {
        try
        {
            static_cast<void>(gameObject.addComponent<engine::PolygonCollider>(std::move(points)));
            return true;
        }
        catch (const std::invalid_argument&)
        {
            return false;
        }
    };

    // Net boven de grens: geldig (Box2D maakt hier ook een vorm van).
    CHECK(isAccepted({{0.0F, 0.0F}, {2.0F, 0.0F}, {1.0F, 0.011F}}));
    // Net eronder: afgekeurd, terwijl het kruisproduct (0,018) ver boven een vaste grens als 1e-6 ligt.
    CHECK_FALSE(isAccepted({{0.0F, 0.0F}, {2.0F, 0.0F}, {1.0F, 0.009F}}));
    // Een heel grote, platte vorm met elke hoek ruim 1 cm naast de lijn: geldig.
    CHECK(isAccepted({{0.0F, 0.0F}, {200.0F, 0.0F}, {100.0F, 0.02F}}));
}

TEST_CASE("PolygonCollider keurt ongeldige vormen af", "[unit][runtime][physics]")
{
    engine::Region region;
    engine::GameObject& gameObject = region.createGameObject();

    const auto addPolygon = [&gameObject](std::vector<engine::Vector2> points)
    { static_cast<void>(gameObject.addComponent<engine::PolygonCollider>(std::move(points))); };

    SECTION("Te weinig punten")
    {
        CHECK_THROWS_AS(addPolygon({}), std::invalid_argument);
        CHECK_THROWS_AS(addPolygon({{0.0F, 0.0F}, {1.0F, 0.0F}}), std::invalid_argument);
    }

    SECTION("Te veel punten")
    {
        CHECK_THROWS_AS(addPolygon(regularPolygon(engine::PolygonCollider::maxVertices + 1)), std::invalid_argument);
    }

    SECTION("Hol (een pijlpunt naar binnen)")
    {
        CHECK_THROWS_AS(addPolygon({{0.0F, 0.0F}, {4.0F, 0.0F}, {4.0F, 4.0F}, {2.0F, 1.0F}, {0.0F, 4.0F}}),
                        std::invalid_argument);
    }

    SECTION("Drie punten op één lijn")
    {
        CHECK_THROWS_AS(addPolygon({{0.0F, 0.0F}, {1.0F, 0.0F}, {2.0F, 0.0F}, {0.0F, 2.0F}}), std::invalid_argument);
    }

    SECTION("Twee keer hetzelfde punt")
    {
        CHECK_THROWS_AS(addPolygon({{0.0F, 0.0F}, {0.0F, 0.0F}, {1.0F, 0.0F}, {0.0F, 1.0F}}), std::invalid_argument);
    }

    SECTION("Bijna plat: het middelste punt ligt minder dan minCornerOffset naast de lijn")
    {
        // Box2D zou hier geen vorm van kunnen maken (de collider zou dan stilletjes niet botsen).
        CHECK_THROWS_AS(addPolygon({{0.0F, 0.0F}, {2.0F, 0.0F}, {1.0F, 0.009F}}), std::invalid_argument);
        CHECK_THROWS_AS(addPolygon({{0.0F, 0.0F}, {2.0F, 0.0F}, {1.0F, 0.0001F}}), std::invalid_argument);
    }

    SECTION("NaN of oneindig in een punt")
    {
        CHECK_THROWS_AS(addPolygon({{0.0F, 0.0F}, {notANumber, 0.0F}, {0.0F, 1.0F}}), std::invalid_argument);
        CHECK_THROWS_AS(addPolygon({{0.0F, 0.0F}, {1.0F, 0.0F}, {0.0F, infinite}}), std::invalid_argument);
    }

    CHECK_FALSE(gameObject.hasComponent<engine::PolygonCollider>());
}

TEST_CASE("PolygonCollider::setVertices", "[unit][runtime][physics]")
{
    engine::Region region;
    auto& polygon = region.createGameObject().addComponent<engine::PolygonCollider>(triangleCounterClockwise);

    SECTION("Geldige vorm vervangt de oude en verhoogt de revision")
    {
        polygon.setVertices(square);
        CHECK(polygon.getVertices() == square);
        CHECK(polygon.getRevision() == 1);
    }

    SECTION("Ongeldige vorm laat de oude vorm en revision staan")
    {
        CHECK_THROWS_AS(polygon.setVertices({{0.0F, 0.0F}, {1.0F, 0.0F}}), std::invalid_argument);
        CHECK(polygon.getVertices() == triangleCounterClockwise);
        CHECK(polygon.getRevision() == 0);
    }
}
