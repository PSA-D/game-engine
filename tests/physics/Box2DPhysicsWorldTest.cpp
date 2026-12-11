// Laag: UNIT (met echte Box2D). Box2DPhysicsWorld: aanmaken en beheren van bodies en shapes,
// simulatie, botsingen (geen objecten door elkaar), triggers, layers en raycasts.

#include "backends/box2d/Box2DPhysicsWorld.h"

#include "subsystems/physics/IPhysicsWorld.h"
#include "subsystems/physics/PhysicsTypes.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>

namespace engine::backends
{
    namespace
    {
        using Catch::Matchers::WithinAbs;
        using subsystems::BodyDesc;
        using subsystems::BodyHandle;
        using subsystems::ContactEvent;
        using subsystems::ContactKind;
        using subsystems::IPhysicsWorld;
        using subsystems::ShapeDesc;
        using subsystems::ShapeHandle;
        using subsystems::ShapeType;

        constexpr float frameTime{1.0F / 60.0F};
        constexpr float notANumber{std::numeric_limits<float>::quiet_NaN()};

        constexpr int substeps{4};

        std::unique_ptr<IPhysicsWorld> makeWorld(Vector2 gravity = {0.0F, 10.0F})
        {
            return std::make_unique<Box2DPhysicsWorld>(gravity, substeps);
        }

        void simulate(IPhysicsWorld& world, float seconds)
        {
            const int steps = static_cast<int>(std::lround(seconds / frameTime));
            for (int i = 0; i < steps; ++i)
                world.step(frameTime);
        }

        BodyHandle addBody(IPhysicsWorld& world, BodyType type, Vector2 position)
        {
            BodyDesc desc;
            desc.type = type;
            desc.position = position;
            return world.createBody(desc);
        }

        ShapeDesc circleShape(float radius)
        {
            ShapeDesc desc;
            desc.type = ShapeType::Circle;
            desc.radius = radius;
            return desc;
        }

        ShapeDesc boxShape(Vector2 size)
        {
            ShapeDesc desc;
            desc.type = ShapeType::Box;
            desc.size = size;
            return desc;
        }

        // Een static vloer van 20 breed en 1 hoog, met de bovenkant op y = 10 (y-as naar beneden).
        BodyHandle addFloor(IPhysicsWorld& world, ShapeHandle* shapeOut = nullptr)
        {
            const BodyHandle floor = addBody(world, BodyType::Static, {0.0F, 10.5F});
            const ShapeHandle shape = world.addShape(floor, boxShape({20.0F, 1.0F}));
            if (shapeOut != nullptr)
                *shapeOut = shape;
            return floor;
        }

        bool containsContact(
            const std::vector<ContactEvent>& events, ContactKind kind, ShapeHandle a, ShapeHandle b, bool isTrigger)
        {
            return std::any_of(events.begin(),
                               events.end(),
                               [&](const ContactEvent& event)
                               {
                                   const bool sameShapes = (event.shapeA == a && event.shapeB == b) ||
                                                           (event.shapeA == b && event.shapeB == a);
                                   return event.kind == kind && sameShapes && event.isTrigger == isTrigger;
                               });
        }
    } // namespace

    // ───────────────────────── Aanmaken en instellingen ─────────────────────────

    TEST_CASE("Box2DPhysicsWorld weigert ongeldige instellingen", "[unit][physics][box2d]")
    {
        CHECK_NOTHROW(Box2DPhysicsWorld({0.0F, 9.81F}, 1));
        CHECK_THROWS_AS(Box2DPhysicsWorld({0.0F, 9.81F}, 0), std::invalid_argument);
        CHECK_THROWS_AS(Box2DPhysicsWorld({notANumber, 0.0F}, substeps), std::invalid_argument);
    }

    TEST_CASE("Box2DPhysicsWorld: zwaartekracht instellen en uitlezen", "[unit][physics][box2d]")
    {
        auto world = makeWorld({0.0F, 9.81F});
        CHECK(world->getGravity() == Vector2{0.0F, 9.81F});

        world->setGravity({1.0F, -2.0F});
        CHECK(world->getGravity() == Vector2{1.0F, -2.0F});

        world->setGravity({notANumber, 0.0F}); // genegeerd
        CHECK(world->getGravity() == Vector2{1.0F, -2.0F});
    }

    TEST_CASE("Box2DPhysicsWorld beheert bodies met handles", "[unit][physics][box2d]")
    {
        auto world = makeWorld();

        SECTION("Een nieuwe body staat op de plek en met de rotatie uit de desc")
        {
            BodyDesc desc;
            desc.position = {3.0F, -4.0F};
            desc.rotation = 0.5F;
            const BodyHandle body = world->createBody(desc);

            REQUIRE(world->isValid(body));
            CHECK(world->getBodyState(body).position == Vector2{3.0F, -4.0F});
            CHECK_THAT(world->getBodyState(body).rotation, WithinAbs(0.5, 1.0e-5));
        }

        SECTION("destroyBody maakt de handle ongeldig, ook als het slot wordt hergebruikt")
        {
            const BodyHandle first = addBody(*world, BodyType::Dynamic, {});
            world->destroyBody(first);
            CHECK_FALSE(world->isValid(first));

            const BodyHandle second = addBody(*world, BodyType::Dynamic, {});
            CHECK(second.id == first.id);                 // slot hergebruikt
            CHECK(second.generation != first.generation); // maar een nieuwe generation
            CHECK(world->isValid(second));
            CHECK_FALSE(world->isValid(first));
        }

        SECTION("Ongeldige handles en invoer worden genegeerd, zonder crash")
        {
            const BodyHandle invalid{};
            CHECK_FALSE(world->isValid(invalid));
            CHECK_NOTHROW(world->destroyBody(invalid));
            CHECK_NOTHROW(world->setVelocity(invalid, {1.0F, 0.0F}));
            CHECK_NOTHROW(world->setAngularVelocity(invalid, 1.0F));
            CHECK_NOTHROW(world->applyForce(invalid, {1.0F, 0.0F}));
            CHECK_NOTHROW(world->applyImpulse(invalid, {1.0F, 0.0F}));
            CHECK_NOTHROW(world->setBodyTransform(invalid, {}, 0.0F));
            CHECK_NOTHROW(world->setBodyEnabled(invalid, false));
            CHECK_NOTHROW(world->removeShape(ShapeHandle{}));
            CHECK(world->getBodyState(invalid).position == Vector2{});
            CHECK(world->addShape(invalid, circleShape(1.0F)).id == ShapeHandle::invalidId);

            BodyDesc broken;
            broken.position = {notANumber, 0.0F};
            CHECK_FALSE(world->isValid(world->createBody(broken)));
        }

        SECTION("Ongeldige vormen geven een ongeldige shape-handle")
        {
            const BodyHandle body = addBody(*world, BodyType::Dynamic, {});
            CHECK(world->addShape(body, circleShape(0.0F)).id == ShapeHandle::invalidId);
            CHECK(world->addShape(body, boxShape({-1.0F, 1.0F})).id == ShapeHandle::invalidId);

            ShapeDesc tooManyPoints;
            tooManyPoints.type = ShapeType::Polygon;
            tooManyPoints.vertices.assign(9, Vector2{});
            CHECK(world->addShape(body, tooManyPoints).id == ShapeHandle::invalidId);

            ShapeDesc tooBouncy = circleShape(1.0F);
            tooBouncy.bounciness = 2.0F;
            CHECK(world->addShape(body, tooBouncy).id == ShapeHandle::invalidId);
        }

        SECTION("Een body vernietigen met vormen erop, en daarna verder simuleren")
        {
            const BodyHandle body = addBody(*world, BodyType::Dynamic, {});
            const ShapeHandle shape = world->addShape(body, circleShape(0.5F));
            world->destroyBody(body);

            CHECK_NOTHROW(world->removeShape(shape)); // al weg met de body: genegeerd
            CHECK_NOTHROW(simulate(*world, 0.1F));
        }
    }

    // ───────────────────────── Simulatie ─────────────────────────

    TEST_CASE("Box2DPhysicsWorld simuleert de bodytypes", "[unit][physics][box2d]")
    {
        auto world = makeWorld({0.0F, 10.0F});

        SECTION("Dynamic valt door de zwaartekracht (y naar beneden)")
        {
            const BodyHandle ball = addBody(*world, BodyType::Dynamic, {0.0F, 0.0F});
            static_cast<void>(world->addShape(ball, circleShape(0.5F)));

            simulate(*world, 1.0F);

            // Vrije val: s = ½·g·t² = 5 na 1 seconde. Box2D integreert in stapjes, dus ongeveer.
            CHECK_THAT(world->getBodyState(ball).position.y, WithinAbs(5.0, 0.2));
            CHECK_THAT(world->getBodyState(ball).linearVelocity.y, WithinAbs(10.0, 0.2));
        }

        SECTION("Static beweegt niet")
        {
            const BodyHandle wall = addBody(*world, BodyType::Static, {2.0F, 3.0F});
            static_cast<void>(world->addShape(wall, boxShape({1.0F, 1.0F})));

            simulate(*world, 1.0F);

            CHECK(world->getBodyState(wall).position == Vector2{2.0F, 3.0F});
        }

        SECTION("Kinematic beweegt alleen met de snelheid die je geeft, zonder zwaartekracht")
        {
            const BodyHandle platform = addBody(*world, BodyType::Kinematic, {0.0F, 0.0F});
            static_cast<void>(world->addShape(platform, boxShape({2.0F, 0.5F})));
            world->setVelocity(platform, {2.0F, 0.0F});

            simulate(*world, 1.0F);

            CHECK_THAT(world->getBodyState(platform).position.x, WithinAbs(2.0, 0.05));
            CHECK_THAT(world->getBodyState(platform).position.y, WithinAbs(0.0, 1.0e-4));
        }

        SECTION("gravityScale 0: zweeft")
        {
            BodyDesc desc;
            desc.gravityScale = 0.0F;
            const BodyHandle balloon = world->createBody(desc);
            static_cast<void>(world->addShape(balloon, circleShape(0.5F)));

            simulate(*world, 1.0F);

            CHECK_THAT(world->getBodyState(balloon).position.y, WithinAbs(0.0, 1.0e-4));
        }
    }

    TEST_CASE("Box2DPhysicsWorld gebruikt de instellingen van body en vorm", "[unit][physics][box2d]")
    {
        auto world = makeWorld({0.0F, 10.0F});
        static_cast<void>(addFloor(*world));

        SECTION("bounciness: een stuiterbal komt weer omhoog")
        {
            const BodyHandle ball = addBody(*world, BodyType::Dynamic, {0.0F, 0.0F});
            ShapeDesc bouncy = circleShape(0.5F);
            bouncy.bounciness = 0.8F;
            static_cast<void>(world->addShape(ball, bouncy));

            bool movedUp = false;
            for (int i = 0; i < 180 && !movedUp; ++i)
            {
                world->step(frameTime);
                movedUp = world->getBodyState(ball).linearVelocity.y < -1.0F; // y naar beneden: negatief = omhoog
            }
            CHECK(movedUp);
        }

        SECTION("linearDamping: valt langzamer")
        {
            const BodyHandle normal = addBody(*world, BodyType::Dynamic, {-5.0F, 0.0F});
            static_cast<void>(world->addShape(normal, circleShape(0.5F)));
            BodyDesc dampedDesc;
            dampedDesc.position = {5.0F, 0.0F};
            dampedDesc.linearDamping = 2.0F;
            const BodyHandle damped = world->createBody(dampedDesc);
            static_cast<void>(world->addShape(damped, circleShape(0.5F)));

            simulate(*world, 0.5F);

            CHECK(world->getBodyState(damped).position.y < world->getBodyState(normal).position.y - 0.2F);
        }

        SECTION("fixedRotation: een kist die over de rand van de vloer hangt, kantelt niet")
        {
            // Vloer loopt van x = -10 tot 10. De kist staat grotendeels naast de rand.
            BodyDesc lockedDesc;
            lockedDesc.position = {10.4F, 8.0F};
            lockedDesc.fixedRotation = true;
            const BodyHandle locked = world->createBody(lockedDesc);
            static_cast<void>(world->addShape(locked, boxShape({1.0F, 1.0F})));

            auto other = makeWorld({0.0F, 10.0F});
            static_cast<void>(addFloor(*other));
            const BodyHandle free = addBody(*other, BodyType::Dynamic, {10.4F, 8.0F});
            static_cast<void>(other->addShape(free, boxShape({1.0F, 1.0F})));

            simulate(*world, 1.0F);
            simulate(*other, 1.0F);

            CHECK_THAT(world->getBodyState(locked).rotation, WithinAbs(0.0, 1.0e-4));
            CHECK(std::abs(other->getBodyState(free).rotation) > 0.1F); // zonder slot kantelt hij wel
        }
    }

    TEST_CASE("Box2DPhysicsWorld past forces, impulses, snelheid en teleport toe", "[unit][physics][box2d]")
    {
        auto world = makeWorld({0.0F, 0.0F}); // zonder zwaartekracht, zodat alleen onze opdracht telt

        // Box van 1×1 met density 1: massa 1, dus snelheid = impuls en versnelling = kracht.
        const BodyHandle crate = addBody(*world, BodyType::Dynamic, {});
        static_cast<void>(world->addShape(crate, boxShape({1.0F, 1.0F})));

        SECTION("Impuls: meteen snelheid")
        {
            world->applyImpulse(crate, {3.0F, 0.0F});
            CHECK_THAT(world->getBodyState(crate).linearVelocity.x, WithinAbs(3.0, 1.0e-4));
        }

        SECTION("Kracht: snelheid na één step = kracht / massa × tijd")
        {
            world->applyForce(crate, {60.0F, 0.0F});
            world->step(frameTime);
            CHECK_THAT(world->getBodyState(crate).linearVelocity.x, WithinAbs(1.0, 1.0e-3));
        }

        SECTION("setVelocity en setBodyTransform")
        {
            world->setVelocity(crate, {0.0F, -4.0F});
            CHECK(world->getBodyState(crate).linearVelocity == Vector2{0.0F, -4.0F});

            world->setBodyTransform(crate, {7.0F, 8.0F}, 1.0F);
            CHECK(world->getBodyState(crate).position == Vector2{7.0F, 8.0F});
            CHECK_THAT(world->getBodyState(crate).rotation, WithinAbs(1.0, 1.0e-5));
        }

        SECTION("setAngularVelocity: de body draait met die snelheid")
        {
            world->setAngularVelocity(crate, 2.0F);
            CHECK_THAT(world->getBodyState(crate).angularVelocity, WithinAbs(2.0, 1.0e-5));

            world->step(frameTime);
            CHECK_THAT(world->getBodyState(crate).rotation, WithinAbs(2.0 * frameTime, 1.0e-3));
        }

        SECTION("setAngularVelocity met NaN wordt genegeerd")
        {
            world->setAngularVelocity(crate, 1.0F);
            world->setAngularVelocity(crate, notANumber);
            CHECK_THAT(world->getBodyState(crate).angularVelocity, WithinAbs(1.0, 1.0e-5));
        }

        SECTION("Een uitgeschakelde body beweegt niet; weer aangezet kan hij weer bewegen")
        {
            world->setVelocity(crate, {5.0F, 0.0F});
            world->setBodyEnabled(crate, false);
            simulate(*world, 0.5F);
            CHECK(world->getBodyState(crate).position == Vector2{});

            world->setBodyEnabled(crate, true);
            world->setVelocity(crate, {5.0F, 0.0F}); // Box2D vergeet de snelheid bij uitschakelen
            simulate(*world, 0.5F);
            CHECK(world->getBodyState(crate).position.x > 1.0F);
        }
    }

    // ───────────────────────── Botsingen ─────────────────────────

    TEST_CASE("Box2DPhysicsWorld: een bal valt op de vloer en blijft erop liggen", "[unit][physics][box2d]")
    {
        auto world = makeWorld();
        ShapeHandle floorShape;
        const BodyHandle floor = addFloor(*world, &floorShape);
        const BodyHandle ball = addBody(*world, BodyType::Dynamic, {0.0F, 0.0F});
        const ShapeHandle ballShape = world->addShape(ball, circleShape(0.5F));

        simulate(*world, 3.0F);

        // De bovenkant van de vloer is y = 10, dus het midden van de bal hoort op 9.5 te liggen.
        const subsystems::BodyState state = world->getBodyState(ball);
        CHECK_THAT(state.position.y, WithinAbs(9.5, 0.02));
        CHECK_THAT(state.linearVelocity.y, WithinAbs(0.0, 0.01));

        SECTION("Er is één begin-contact gemeld tussen bal en vloer")
        {
            const std::vector<ContactEvent> events = world->pollContacts();
            REQUIRE(containsContact(events, ContactKind::Begin, ballShape, floorShape, false));
            const auto begin = std::find_if(events.begin(),
                                            events.end(),
                                            [](const ContactEvent& event) { return event.kind == ContactKind::Begin; });
            const bool bodiesMatch =
                (begin->bodyA == ball && begin->bodyB == floor) || (begin->bodyA == floor && begin->bodyB == ball);
            CHECK(bodiesMatch);

            CHECK(world->pollContacts().empty()); // pollContacts leegt de lijst
        }

        SECTION("Een slapende body die je in de lucht zet, valt weer")
        {
            simulate(*world, 3.0F); // ligt nu stil: Box2D laat hem slapen
            world->setBodyTransform(ball, {0.0F, 0.0F}, 0.0F);
            simulate(*world, 0.5F);

            CHECK(world->getBodyState(ball).position.y > 0.5F);
        }

        SECTION("Wegteleporteren geeft een end-contact")
        {
            static_cast<void>(world->pollContacts());
            world->setBodyTransform(ball, {0.0F, -20.0F}, 0.0F);
            world->step(frameTime);

            CHECK(containsContact(world->pollContacts(), ContactKind::End, ballShape, floorShape, false));
        }
    }

    TEST_CASE("Box2DPhysicsWorld: dingen gaan niet door elkaar heen", "[unit][physics][box2d]")
    {
        auto world = makeWorld();
        static_cast<void>(addFloor(*world));

        SECTION("Twee gestapelde kisten blijven op elkaar staan")
        {
            const BodyHandle lower = addBody(*world, BodyType::Dynamic, {0.0F, 8.0F});
            static_cast<void>(world->addShape(lower, boxShape({1.0F, 1.0F})));
            const BodyHandle upper = addBody(*world, BodyType::Dynamic, {0.0F, 6.0F});
            static_cast<void>(world->addShape(upper, boxShape({1.0F, 1.0F})));

            simulate(*world, 3.0F);

            CHECK_THAT(world->getBodyState(lower).position.y, WithinAbs(9.5, 0.02));
            CHECK_THAT(world->getBodyState(upper).position.y, WithinAbs(8.5, 0.03));
        }

        SECTION("Een snelle kogel gaat niet door een dunne muur (continuous collision)")
        {
            auto noGravity = makeWorld({0.0F, 0.0F});
            const BodyHandle wall = addBody(*noGravity, BodyType::Static, {10.0F, 0.0F});
            static_cast<void>(noGravity->addShape(wall, boxShape({0.1F, 4.0F})));
            const BodyHandle bullet = addBody(*noGravity, BodyType::Dynamic, {0.0F, 0.0F});
            static_cast<void>(noGravity->addShape(bullet, circleShape(0.1F)));

            // 600 units/s: per step van 1/60 s legt de kogel 10 units af, veel meer dan de muur dik is.
            noGravity->setVelocity(bullet, {600.0F, 0.0F});
            simulate(*noGravity, 0.5F);

            CHECK(noGravity->getBodyState(bullet).position.x < 10.0F);
        }
    }

    TEST_CASE("Box2DPhysicsWorld: triggers merken, maar houden niets tegen", "[unit][physics][box2d]")
    {
        auto world = makeWorld();
        const BodyHandle zone = addBody(*world, BodyType::Static, {0.0F, 5.0F});
        ShapeDesc sensor = boxShape({4.0F, 1.0F});
        sensor.isTrigger = true;
        const ShapeHandle zoneShape = world->addShape(zone, sensor);
        const BodyHandle ball = addBody(*world, BodyType::Dynamic, {0.0F, 0.0F});
        const ShapeHandle ballShape = world->addShape(ball, circleShape(0.5F));

        std::vector<ContactEvent> events;
        for (int i = 0; i < 120; ++i)
        {
            world->step(frameTime);
            const std::vector<ContactEvent> frame = world->pollContacts();
            events.insert(events.end(), frame.begin(), frame.end());
        }

        CHECK(containsContact(events, ContactKind::Begin, zoneShape, ballShape, true));
        CHECK(containsContact(events, ContactKind::End, zoneShape, ballShape, true));
        CHECK(world->getBodyState(ball).position.y > 6.0F); // erdoorheen gevallen
    }

    TEST_CASE("Box2DPhysicsWorld: layers bepalen wie met wie botst", "[unit][physics][box2d]")
    {
        auto world = makeWorld();
        const BodyHandle floor = addBody(*world, BodyType::Static, {0.0F, 10.5F});
        ShapeDesc floorDesc = boxShape({20.0F, 1.0F});
        floorDesc.collidesWith = ~(1U << 1U); // botst met alles behalve layer 1
        static_cast<void>(world->addShape(floor, floorDesc));

        const BodyHandle ghost = addBody(*world, BodyType::Dynamic, {0.0F, 0.0F});
        ShapeDesc ghostDesc = circleShape(0.5F);
        ghostDesc.layer = 1;
        static_cast<void>(world->addShape(ghost, ghostDesc));

        simulate(*world, 2.0F);

        CHECK(world->getBodyState(ghost).position.y > 11.0F); // door de vloer gevallen
        CHECK(world->pollContacts().empty());
    }

    TEST_CASE("Box2DPhysicsWorld: removeShape haalt de vorm weg", "[unit][physics][box2d]")
    {
        auto world = makeWorld();
        ShapeHandle floorShape;
        static_cast<void>(addFloor(*world, &floorShape));
        const BodyHandle ball = addBody(*world, BodyType::Dynamic, {0.0F, 0.0F});
        static_cast<void>(world->addShape(ball, circleShape(0.5F)));
        simulate(*world, 2.0F);
        REQUIRE(world->getBodyState(ball).position.y < 10.0F);

        world->removeShape(floorShape);
        simulate(*world, 1.0F);

        CHECK(world->getBodyState(ball).position.y > 10.0F);
    }

    // ───────────────────────── Raycast ─────────────────────────

    TEST_CASE("Box2DPhysicsWorld::raycast", "[unit][physics][box2d]")
    {
        auto world = makeWorld();
        ShapeHandle floorShape;
        const BodyHandle floor = addFloor(*world, &floorShape);

        SECTION("Raakt de vloer recht onder de oorsprong")
        {
            const auto hit = world->raycast({0.0F, 0.0F}, {0.0F, 1.0F}, 100.0F, ShapeDesc::allLayers);

            REQUIRE(hit.has_value());
            CHECK(hit->body == floor);
            CHECK(hit->shape == floorShape);
            CHECK_THAT(hit->distance, WithinAbs(10.0, 1.0e-3));
            CHECK_THAT(hit->point.y, WithinAbs(10.0, 1.0e-3));
            CHECK_THAT(hit->normal.y, WithinAbs(-1.0, 1.0e-3));
        }

        SECTION("Te kort, de andere kant op, of een layer die niet in het masker zit: geen treffer")
        {
            CHECK_FALSE(world->raycast({0.0F, 0.0F}, {0.0F, 1.0F}, 5.0F, ShapeDesc::allLayers).has_value());
            CHECK_FALSE(world->raycast({0.0F, 0.0F}, {0.0F, -1.0F}, 100.0F, ShapeDesc::allLayers).has_value());
            CHECK_FALSE(world->raycast({0.0F, 0.0F}, {0.0F, 1.0F}, 100.0F, 0b10U).has_value()); // vloer is layer 0
            CHECK_FALSE(world->raycast({0.0F, 0.0F}, {0.0F, 0.0F}, 100.0F, ShapeDesc::allLayers).has_value());
        }
    }
} // namespace engine::backends
