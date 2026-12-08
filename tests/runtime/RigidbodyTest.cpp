// Laag: UNIT. Rigidbody-component: instellingen, controles, revision en gebufferde opdrachten.

#include "runtime/RigidBody.h"

#include "runtime/GameObject.h"
#include "runtime/Region.h"

#include <catch2/catch_test_macros.hpp>
#include <limits>
#include <stdexcept>

namespace
{
    constexpr float NOT_A_NUMBER{std::numeric_limits<float>::quiet_NaN()};
    constexpr float INFINITE{std::numeric_limits<float>::infinity()};
} // namespace

TEST_CASE("Rigidbody kan aan een GameObject worden toegevoegd", "[unit][runtime][physics]")
{
    engine::Region region;
    engine::GameObject& gameObject = region.createGameObject();

    SECTION("Standaardwaarden")
    {
        const auto& rigidbody = gameObject.addComponent<engine::Rigidbody>();

        CHECK(&rigidbody.getOwner() == &gameObject);
        CHECK(gameObject.getComponent<engine::Rigidbody>() == &rigidbody);
        CHECK(rigidbody.getBodyType() == engine::BodyType::Dynamic);
        CHECK(rigidbody.getMass() == 1.0F);
        CHECK(rigidbody.getGravityScale() == 1.0F);
        CHECK(rigidbody.getLinearDamping() == 0.0F);
        CHECK(rigidbody.getAngularDamping() == 0.0F);
        CHECK_FALSE(rigidbody.isFixedRotation());
        CHECK(rigidbody.getVelocity() == engine::Vector2{});
        CHECK(rigidbody.getRevision() == 0);
    }

    SECTION("Bodytype meegeven bij het toevoegen")
    {
        const auto& rigidbody = gameObject.addComponent<engine::Rigidbody>(engine::BodyType::Kinematic);

        CHECK(rigidbody.getBodyType() == engine::BodyType::Kinematic);
    }
}

TEST_CASE("Rigidbody-setters slaan de waarde op en verhogen de revision", "[unit][runtime][physics]")
{
    engine::Region region;
    auto& rigidbody = region.createGameObject().addComponent<engine::Rigidbody>();

    rigidbody.setBodyType(engine::BodyType::Static);
    CHECK(rigidbody.getBodyType() == engine::BodyType::Static);
    CHECK(rigidbody.getRevision() == 1);

    rigidbody.setMass(2.5F);
    CHECK(rigidbody.getMass() == 2.5F);
    CHECK(rigidbody.getRevision() == 2);

    rigidbody.setGravityScale(0.5F);
    CHECK(rigidbody.getGravityScale() == 0.5F);
    CHECK(rigidbody.getRevision() == 3);

    rigidbody.setLinearDamping(0.25F);
    CHECK(rigidbody.getLinearDamping() == 0.25F);
    CHECK(rigidbody.getRevision() == 4);

    rigidbody.setAngularDamping(0.75F);
    CHECK(rigidbody.getAngularDamping() == 0.75F);
    CHECK(rigidbody.getRevision() == 5);

    rigidbody.setFixedRotation(true);
    CHECK(rigidbody.isFixedRotation());
    CHECK(rigidbody.getRevision() == 6);
}

TEST_CASE("Rigidbody keurt ongeldige instellingen af", "[unit][runtime][physics]")
{
    engine::Region region;
    auto& rigidbody = region.createGameObject().addComponent<engine::Rigidbody>();

    SECTION("Massa moet groter dan 0 zijn")
    {
        CHECK_THROWS_AS(rigidbody.setMass(0.0F), std::invalid_argument);
        CHECK_THROWS_AS(rigidbody.setMass(-1.0F), std::invalid_argument);
        CHECK_THROWS_AS(rigidbody.setMass(NOT_A_NUMBER), std::invalid_argument);
        CHECK_THROWS_AS(rigidbody.setMass(INFINITE), std::invalid_argument);

        CHECK(rigidbody.getMass() == 1.0F); // oude waarde blijft staan
        CHECK(rigidbody.getRevision() == 0); // niets veranderd, dus geen nieuwe revision
    }

    SECTION("Damping mag 0 zijn, maar niet negatief")
    {
        CHECK_NOTHROW(rigidbody.setLinearDamping(0.0F));
        CHECK_NOTHROW(rigidbody.setAngularDamping(0.0F));

        CHECK_THROWS_AS(rigidbody.setLinearDamping(-0.1F), std::invalid_argument);
        CHECK_THROWS_AS(rigidbody.setLinearDamping(NOT_A_NUMBER), std::invalid_argument);
        CHECK_THROWS_AS(rigidbody.setAngularDamping(-0.1F), std::invalid_argument);
        CHECK_THROWS_AS(rigidbody.setAngularDamping(INFINITE), std::invalid_argument);

        CHECK(rigidbody.getLinearDamping() == 0.0F);
        CHECK(rigidbody.getAngularDamping() == 0.0F);
    }

    SECTION("gravityScale mag 0 en negatief zijn, maar moet eindig zijn")
    {
        CHECK_NOTHROW(rigidbody.setGravityScale(0.0F));
        CHECK_NOTHROW(rigidbody.setGravityScale(-1.0F));
        CHECK(rigidbody.getGravityScale() == -1.0F);

        CHECK_THROWS_AS(rigidbody.setGravityScale(NOT_A_NUMBER), std::invalid_argument);
        CHECK_THROWS_AS(rigidbody.setGravityScale(INFINITE), std::invalid_argument);
        CHECK(rigidbody.getGravityScale() == -1.0F);
    }
}

TEST_CASE("Rigidbody buffert opdrachten tot physics ze ophaalt", "[unit][runtime][physics]")
{
    engine::Region region;
    auto& rigidbody = region.createGameObject().addComponent<engine::Rigidbody>();

    SECTION("Zonder opdrachten is het lijstje leeg")
    {
        const engine::RigidbodyCommands commands = rigidbody.takePendingCommands();

        CHECK(commands.force == engine::Vector2{});
        CHECK(commands.impulse == engine::Vector2{});
        CHECK_FALSE(commands.velocity.has_value());
    }

    SECTION("addForce telt op en takePendingCommands maakt het lijstje leeg")
    {
        rigidbody.addForce({1.0F, 2.0F});
        rigidbody.addForce({3.0F, -1.0F});

        CHECK(rigidbody.takePendingCommands().force == engine::Vector2{4.0F, 1.0F});
        CHECK(rigidbody.takePendingCommands().force == engine::Vector2{});
    }

    SECTION("addImpulse telt op")
    {
        rigidbody.addImpulse({0.0F, -8.0F});
        rigidbody.addImpulse({1.0F, 0.0F});

        CHECK(rigidbody.takePendingCommands().impulse == engine::Vector2{1.0F, -8.0F});
    }

    SECTION("setVelocity is meteen zichtbaar en komt één keer in het lijstje")
    {
        rigidbody.setVelocity({5.0F, 0.0F});

        CHECK(rigidbody.getVelocity() == engine::Vector2{5.0F, 0.0F});

        const engine::RigidbodyCommands first = rigidbody.takePendingCommands();
        REQUIRE(first.velocity.has_value());
        CHECK(*first.velocity == engine::Vector2{5.0F, 0.0F});

        CHECK_FALSE(rigidbody.takePendingCommands().velocity.has_value());
        CHECK(rigidbody.getVelocity() == engine::Vector2{5.0F, 0.0F}); // snelheid zelf blijft staan
    }

    SECTION("Opdrachten veranderen de revision niet")
    {
        rigidbody.addForce({1.0F, 0.0F});
        rigidbody.addImpulse({1.0F, 0.0F});
        rigidbody.setVelocity({1.0F, 0.0F});
        static_cast<void>(rigidbody.takePendingCommands());

        CHECK(rigidbody.getRevision() == 0);
    }
}

TEST_CASE("syncVelocity werkt de snelheid bij zonder opdracht te maken", "[unit][runtime][physics]")
{
    engine::Region region;
    auto& rigidbody = region.createGameObject().addComponent<engine::Rigidbody>();

    rigidbody.syncVelocity({0.0F, 9.81F});

    CHECK(rigidbody.getVelocity() == engine::Vector2{0.0F, 9.81F});
    CHECK_FALSE(rigidbody.takePendingCommands().velocity.has_value()); // anders stuurt physics hem terug
    CHECK(rigidbody.getRevision() == 0);                               // anders elk frame opnieuw opbouwen
}
