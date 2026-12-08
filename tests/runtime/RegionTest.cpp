// Laag: UNIT. Alles in het geheugen. Region wordt getest met echte GameObjects.

#include "runtime/Region.h"

#include "runtime/GameObject.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace engine
{
    namespace
    {
        class CloneableComponent final : public Component
        {
        public:
            CloneableComponent(GameObject& owner, int value)
                : Component(owner)
                , value(value)
            {
            }

            [[nodiscard]] std::unique_ptr<Component> clone(GameObject& newOwner) const override
            {
                return std::make_unique<CloneableComponent>(newOwner, value);
            }

            int value;
        };

        class NonCloneableComponent final : public Component
        {
        public:
            using Component::Component;
        };

        auto namesOf(const Region& region) -> std::vector<std::string>
        {
            std::vector<std::string> names;
            for (const auto* gameObject : region.getGameObjects())
                names.push_back(gameObject->getName());
            return names;
        }
    } // namespace

    TEST_CASE("Een nieuwe Region heeft een naam", "[unit][runtime]")
    {
        const Region region("Start");

        CHECK(region.getName() == "Start");
    }

    TEST_CASE("createGameObject maakt een object in deze Region", "[unit][runtime]")
    {
        Region region("Start");

        auto& player = region.createGameObject("Player");

        CHECK(player.getName() == "Player");
        CHECK(&player.getRegion() == &region);
        REQUIRE(region.getGameObjects().size() == 1);
        CHECK(region.getGameObjects().front() == &player);
    }

    TEST_CASE("GameObjects staan in volgorde van aanmaken", "[unit][runtime]")
    {
        Region region("Start");
        region.createGameObject("A");
        region.createGameObject("B");
        region.createGameObject("C");

        CHECK(namesOf(region) == std::vector<std::string>{"A", "B", "C"});
    }

    TEST_CASE("Ids zijn uniek en nooit 0, ook over Regions heen", "[unit][runtime]")
    {
        Region first("Een");
        Region second("Twee");
        std::set<std::uint64_t> ids;

        for (int index = 0; index < 100; ++index)
        {
            ids.insert(first.createGameObject("x").getId());
            ids.insert(second.createGameObject("y").getId());
        }

        CHECK(ids.size() == 200);
        CHECK_FALSE(ids.contains(0));
    }

    TEST_CASE("Een referentie blijft geldig als er meer objecten bijkomen", "[unit][runtime]")
    {
        Region region("Start");
        auto& first = region.createGameObject("Eerste");

        for (int index = 0; index < 1000; ++index)
            region.createGameObject("Vulling");

        CHECK(first.getName() == "Eerste");
    }

    TEST_CASE("Een object verdwijnt pas bij processPendingDestruction", "[unit][runtime]")
    {
        Region region("Start");
        auto& doomed = region.createGameObject("A");
        region.createGameObject("B");

        doomed.destroy();

        CHECK(doomed.isPendingDestroy());
        CHECK(region.getGameObjects().size() == 1); // nog aanwezig tot het opruimen

        region.processPendingDestruction();

        CHECK(namesOf(region) == std::vector<std::string>{"B"});
    }

    TEST_CASE("requestDestroy werkt ook rechtstreeks", "[unit][runtime]")
    {
        Region region("Start");
        auto& doomed = region.createGameObject("A");

        region.requestDestroy(doomed);
        region.processPendingDestruction();

        CHECK(region.getGameObjects().empty());
    }

    TEST_CASE("Meerdere keren aanvragen vernietigt het object maar één keer", "[unit][runtime]")
    {
        Region region("Start");
        auto& doomed = region.createGameObject("A");
        region.createGameObject("B");

        doomed.destroy();
        doomed.destroy();
        region.requestDestroy(doomed);
        region.processPendingDestruction();

        CHECK(namesOf(region) == std::vector<std::string>{"B"});
    }

    TEST_CASE("De volgorde van de overige objecten blijft na vernietigen gelijk", "[unit][runtime]")
    {
        Region region("Start");
        region.createGameObject("A");
        region.createGameObject("B").destroy();
        region.createGameObject("C");
        region.createGameObject("D");

        region.processPendingDestruction();

        CHECK(namesOf(region) == std::vector<std::string>{"A", "C", "D"});
    }

    TEST_CASE("Een id wordt na vernietigen niet opnieuw gebruikt", "[unit][runtime]")
    {
        Region region("Start");
        auto& doomed = region.createGameObject("A");
        const auto oldId = doomed.getId();
        doomed.destroy();
        region.processPendingDestruction();

        const auto newId = region.createGameObject("B").getId();

        CHECK(newId != oldId);
    }

    TEST_CASE("Een ouder vernietigen vernietigt ook al zijn nakomelingen", "[unit][runtime]")
    {
        Region region("Start");
        auto& parent = region.createGameObject("Ouder");
        auto& child = region.createGameObject("Kind");
        auto& grandchild = region.createGameObject("Kleinkind");
        region.createGameObject("Los");
        auto suc = child.setParent(&parent, false);
        auto suc2 = grandchild.setParent(&child, false);

        parent.destroy();
        region.processPendingDestruction();

        CHECK(namesOf(region) == std::vector<std::string>{"Los"});
        REQUIRE(suc);
        REQUIRE(suc2);
    }

    TEST_CASE("Een kind vernietigen laat de ouder en de rest staan", "[unit][runtime]")
    {
        Region region("Start");
        auto& parent = region.createGameObject("Ouder");
        auto& first = region.createGameObject("Kind 1");
        auto& second = region.createGameObject("Kind 2");
        auto suc = first.setParent(&parent, false);
        auto suc2 = second.setParent(&parent, false);

        first.destroy();
        region.processPendingDestruction();

        CHECK(namesOf(region) == std::vector<std::string>{"Ouder", "Kind 2"});
        REQUIRE(parent.getChildren().size() == 1);
        CHECK(parent.getChildren().front() == &second);
        REQUIRE(suc);
        REQUIRE(suc2);
    }

    TEST_CASE("Ouder en kind tegelijk aanvragen geeft geen probleem", "[unit][runtime]")
    {
        Region region("Start");
        auto& parent = region.createGameObject("Ouder");
        auto& child = region.createGameObject("Kind");
        auto suc = child.setParent(&parent, false);

        child.destroy();
        parent.destroy();
        region.processPendingDestruction();

        CHECK(region.getGameObjects().empty());
        REQUIRE(suc);
    }

    TEST_CASE("Een object van een andere Region wordt genegeerd", "[unit][runtime]")
    {
        Region region("Een");
        Region other("Twee");
        auto& foreign = other.createGameObject("Vreemd");

        region.requestDestroy(foreign);
        region.processPendingDestruction();
        other.processPendingDestruction();

        CHECK(other.getGameObjects().size() == 1);
    }

    TEST_CASE("processPendingDestruction zonder verzoeken doet niets", "[unit][runtime]")
    {
        Region region("Start");
        region.createGameObject("A");

        region.processPendingDestruction();

        CHECK(region.getGameObjects().size() == 1);
    }

    TEST_CASE("Een GameObject kan via detach en adopt naar een andere Region verplaatst worden", "[unit][runtime]")
    {
        Region source("Bron");
        Region target("Doel");
        auto& player = source.createGameObject("Speler");
        const uint64_t id = player.getId();

        auto detached = source.detach(id);
        REQUIRE(detached != nullptr);
        CHECK(source.getGameObjects().empty());

        target.adopt(std::move(detached));
        REQUIRE(target.getGameObjects().size() == 1);
        CHECK(target.getGameObjects().front()->getId() == id);
        auto& adopted = *target.getGameObjects().front();
        CHECK(&adopted.getRegion() == &target);

        target.requestDestroy(adopted);
        target.processPendingDestruction();
        CHECK(target.getGameObjects().empty());
    }

    TEST_CASE("detach met onbekend id geeft nullptr terug en laat Region intact", "[unit][runtime]")
    {
        Region region("Start");
        region.createGameObject("A");

        auto detached = region.detach(999999);

        CHECK(detached == nullptr);
        CHECK(region.getGameObjects().size() == 1);
    }

    TEST_CASE("GameObject clone kopieert waarden, componenten en de child hierarchy", "[unit][runtime]")
    {
        Region region("Main");
        GameObject& source = region.createGameObject("Player");
        source.setTag("player");
        source.getTransform().setLocalPosition({12.0F, 34.0F});
        source.getTransform().setLocalRotation(0.75F);
        source.getTransform().setLocalScale({2.0F, 3.0F});
        auto& sourceComponent = source.addComponent<CloneableComponent>(42);
        sourceComponent.setEnabled(false);

        GameObject& child = region.createGameObject("Weapon");
        child.getTransform().setLocalPosition({5.0F, 0.0F});
        REQUIRE(child.setParent(&source, false));
        GameObject& grandchild = region.createGameObject("Gem");
        REQUIRE(grandchild.setParent(&child, false));

        GameObject& clone = source.clone("Player copy");

        CHECK(clone.getId() != source.getId());
        CHECK(clone.getName() == "Player copy");
        CHECK(clone.getTag() == source.getTag());
        CHECK(&clone.getRegion() == &region);
        CHECK(clone.getParent() == nullptr);
        CHECK(clone.getTransform().getLocalPosition() == source.getTransform().getLocalPosition());
        CHECK(clone.getTransform().getLocalRotation() == source.getTransform().getLocalRotation());
        CHECK(clone.getTransform().getLocalScale() == source.getTransform().getLocalScale());

        const auto* clonedComponent = clone.getComponent<CloneableComponent>();
        REQUIRE(clonedComponent != nullptr);
        CHECK(clonedComponent->value == 42);
        CHECK_FALSE(clonedComponent->isEnabled());

        REQUIRE(clone.getChildren().size() == 1);
        GameObject* clonedChild = clone.getChildren().front();
        CHECK(clonedChild != &child);
        CHECK(clonedChild->getName() == child.getName());
        CHECK(clonedChild->getTransform().getLocalPosition() == child.getTransform().getLocalPosition());
        REQUIRE(clonedChild->getChildren().size() == 1);
        CHECK(clonedChild->getChildren().front()->getName() == "Gem");
        CHECK(clonedChild->getChildren().front()->getParent() == clonedChild);
        CHECK(region.getGameObjects().size() == 6);
    }

    TEST_CASE("Cloning a non-cloneable component fails without adding partial objects", "[unit][runtime]")
    {
        Region region("Main");
        GameObject& source = region.createGameObject("Source");
        source.addComponent<CloneableComponent>(7);
        source.addComponent<NonCloneableComponent>();
        region.createGameObject("Existing");

        CHECK_THROWS_AS(source.clone(), std::logic_error);
        CHECK(region.getGameObjects().size() == 2);
        CHECK(region.findGameObjectByName("Source") == &source);
    }
} // namespace engine
