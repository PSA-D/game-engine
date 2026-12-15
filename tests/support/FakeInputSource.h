#pragma once

#include "platform/Events.h"
#include "platform/IInputSource.h"
#include "platform/INativeEventListener.h"
#include "utils/KeyCode.h"

#include <algorithm>
#include <optional>
#include <queue>
#include <vector>

namespace engine::testing
{
    // IInputSource voor tests: geeft de events terug die de test er met pushEvent() in zet.
    class FakeInputSource : public platform::IInputSource
    {
    public:
        std::optional<platform::PlatformEvent> pollEvent() override
        {
            if (events.empty())
                return std::nullopt;

            platform::PlatformEvent event = events.front();
            events.pop();
            return event;
        }

        void addNativeEventListener(platform::INativeEventListener* listener) override
        {
            listeners.push_back(listener);
        }

        void removeNativeEventListener(platform::INativeEventListener* listener) override
        {
            std::erase(listeners, listener);
        }

        void pushEvent(const platform::PlatformEvent& event)
        {
            events.push(event);
        }

        void pushKey(KeyCode key, bool pressed, bool repeat = false)
        {
            pushEvent(platform::KeyEvent{key, {}, pressed, repeat});
        }

        [[nodiscard]] const std::vector<platform::INativeEventListener*>& getListeners() const noexcept
        {
            return listeners;
        }

    private:
        std::queue<platform::PlatformEvent> events;
        std::vector<platform::INativeEventListener*> listeners;
    };
} // namespace engine::testing
