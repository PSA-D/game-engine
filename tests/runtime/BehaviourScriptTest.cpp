#include "runtime/BehaviourScript.h"

#include "runtime/GameObject.h"
#include "runtime/Region.h"

#include <catch2/catch_test_macros.hpp>
#include <memory>

namespace
{
    class CountingBehaviour final : public engine::BehaviourScript
    {
    public:
        using BehaviourScript::BehaviourScript;

        int startCount{0};
        int updateCount{0};
        int destroyCount{0};

        void onStart() override
        {
            ++startCount;
        }

        void onUpdate() override
        {
            ++updateCount;
        }

        void onDestroy() override
        {
            ++destroyCount;
        }
    };

    class RemovingBehaviour final : public engine::BehaviourScript
    {
    public:
        using BehaviourScript::BehaviourScript;

        bool removeInUpdate{false};
        std::shared_ptr<int> destroyCount = std::make_shared<int>();

        void onStart() override {}

        void onUpdate() override
        {
            if (removeInUpdate)
            {
                removeInUpdate = false;
                static_cast<void>(getOwner().removeComponent(*this));
            }
        }

        void onDestroy() override
        {
            ++(*destroyCount);
        }
    };

    class CloneableBehaviour final : public engine::BehaviourScript
    {
    public:
        using BehaviourScript::BehaviourScript;

        [[nodiscard]] std::unique_ptr<engine::Component> clone(engine::GameObject& newOwner) const override
        {
            return std::make_unique<CloneableBehaviour>(newOwner);
        }

        int startCount{0};
        int updateCount{0};

        void onStart() override
        {
            ++startCount;
        }

        void onUpdate() override
        {
            ++updateCount;
        }
    };
} // namespace

TEST_CASE("BehaviourScript lifecycle hooks run in expected order", "[unit][runtime]")
{
    engine::Region region;
    engine::GameObject& gameObject = region.createGameObject();
    auto& behaviour = gameObject.addComponent<CountingBehaviour>();

    SECTION("BehaviourScript is attached to its GameObject")
    {
        CHECK(&behaviour.getOwner() == &gameObject);
    }

    SECTION("onStart runs once before the first update, while onUpdate runs every frame")
    {
        behaviour.update();
        CHECK(behaviour.startCount == 1);
        CHECK(behaviour.updateCount == 1);

        behaviour.update();
        CHECK(behaviour.startCount == 1);
        CHECK(behaviour.updateCount == 2);
    }

    SECTION("onDestroy does not run if the script was never started")
    {
        behaviour.destroy();
        CHECK(behaviour.destroyCount == 0);
    }

    SECTION("onDestroy runs when a started script is destroyed")
    {
        behaviour.update(); // Triggers onStart()
        REQUIRE(behaviour.startCount == 1);

        behaviour.destroy();
        CHECK(behaviour.destroyCount == 1);
    }

    SECTION("Disabled BehaviourScript does not update")
    {
        behaviour.update();
        REQUIRE(behaviour.updateCount == 1);

        behaviour.setEnabled(false);
        behaviour.update();
        CHECK(behaviour.updateCount == 1);
    }
}

TEST_CASE("Removing a started BehaviourScript runs onDestroy", "[unit][runtime]")
{
    engine::Region region;
    engine::GameObject& gameObject = region.createGameObject();
    auto& behaviour = gameObject.addComponent<RemovingBehaviour>();
    const std::shared_ptr<int> destroyCount = behaviour.destroyCount;

    behaviour.update();
    behaviour.removeInUpdate = true;
    gameObject.updateBehaviours();

    CHECK(*destroyCount == 1);
    CHECK_FALSE(gameObject.hasComponent<RemovingBehaviour>());
}

TEST_CASE("Cloned behaviours begin with a fresh lifecycle", "[unit][runtime]")
{
    engine::Region region;
    engine::GameObject& source = region.createGameObject("Source");
    auto& sourceBehaviour = source.addComponent<CloneableBehaviour>();
    sourceBehaviour.update();
    sourceBehaviour.update();
    sourceBehaviour.setEnabled(false);

    engine::GameObject& clone = source.clone();

    auto* clonedBehaviour = clone.getComponent<CloneableBehaviour>();
    REQUIRE(clonedBehaviour != nullptr);
    CHECK(clonedBehaviour->isEnabled() == sourceBehaviour.isEnabled());
    CHECK(clonedBehaviour->startCount == 0);
    CHECK(clonedBehaviour->updateCount == 0);

    clonedBehaviour->setEnabled(true);
    clonedBehaviour->update();
    CHECK(clonedBehaviour->startCount == 1);
    CHECK(clonedBehaviour->updateCount == 1);
}
