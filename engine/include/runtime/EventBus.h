#pragma once

#include "Subscription.h"

#include <any>
#include <cstdint>
#include <functional>
#include <typeindex>
#include <utility>
#include <vector>

namespace engine
{
    class EventBus
    {
    public:
        template <typename T>
        auto subscribe(std::function<void(const T&)> callback) -> Subscription
        {
            const std::uint64_t id = nextSubscriberId_++;
            subscribers_.push_back(Subscriber{
                id,
                typeid(T),
                [callback = std::move(callback)](const std::any& value) { callback(std::any_cast<const T&>(value)); },
            });
            return Subscription(
                [this, id]
                {
                    for (auto& subscriber : subscribers_)
                    {
                        if (subscriber.id == id)
                        {
                            subscriber.connected = false;
                            break;
                        }
                    }
                });
        }

        template <typename T>
        void publish(T event)
        {
            pending_.push_back(PendingEvent{typeid(T), std::any{std::move(event)}});
        }

        void dispatchPending();

    private:
        struct Subscriber
        {
            std::uint64_t id;
            std::type_index type;
            std::function<void(const std::any&)> invoker;
            bool connected{true};
        };

        struct PendingEvent
        {
            std::type_index type;
            std::any value;
        };

        std::vector<Subscriber> subscribers_;
        std::vector<PendingEvent> pending_;
        std::uint64_t nextSubscriberId_{1};
    };
} // namespace engine
