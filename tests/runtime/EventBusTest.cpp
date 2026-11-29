#include "runtime/EventBus.h"

#include "runtime/SceneManager.h"

#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <vector>

namespace engine
{
    TEST_CASE("EventBus snapshot excludes subscribers added during dispatch", "[unit][runtime]")
    {
        EventBus bus;
        int received = 0;
        std::vector<Subscription> newSubscriptions;
        auto subscription = bus.subscribe<int>(
            [&bus, &received, &newSubscriptions](const int&)
            {
                ++received;
                newSubscriptions.push_back(bus.subscribe<int>([](const int&) {}));
            });

        bus.publish(1);
        bus.dispatchPending();
        CHECK(received == 1);

        bus.publish(2);
        bus.dispatchPending();
        CHECK(received == 2);
        subscription.unsubscribe();
    }

    TEST_CASE("Unloading a Scene publishes stable scene identity", "[unit][runtime]")
    {
        EventBus bus;
        SceneManager manager(bus);
        Scene& scene = manager.createScene("Main");
        const std::uint64_t sceneId = scene.getId();
        const std::string sceneName = scene.getName();
        REQUIRE(manager.activateScene(scene));

        bool received = false;
        std::uint64_t receivedId = 0;
        std::string receivedName;
        auto subscription = bus.subscribe<SceneDeactivated>(
            [&received, &receivedId, &receivedName](const SceneDeactivated& event)
            {
                received = true;
                receivedId = event.sceneId;
                receivedName = event.sceneName;
            });

        REQUIRE(manager.unloadScene(scene));
        bus.dispatchPending();

        CHECK(received);
        CHECK(receivedId == sceneId);
        CHECK(receivedName == sceneName);
        subscription.unsubscribe();
    }
} // namespace engine
