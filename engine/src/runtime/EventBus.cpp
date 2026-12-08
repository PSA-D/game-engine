#include "runtime/EventBus.h"

namespace engine
{
    EventBus::~EventBus()
    {
        if (alive_)
        {
            *alive_ = false;
        }
    }

    void EventBus::dispatchPending()
    {
        std::vector<PendingEvent> current;
        current.swap(pending_);
        const std::vector<Subscriber> subscribers = subscribers_;
        for (const auto& event : current)
        {
            for (const auto& subscriber : subscribers)
            {
                if (subscriber.connected && subscriber.type == event.type)
                {
                    subscriber.invoker(event.value);
                }
            }
        }
    }
} // namespace engine
