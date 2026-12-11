#pragma once

#include "platform/IInputSource.h"

#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace engine::test
{
    // Testdubbel voor IInputSource: levert vooraf ingeplande events in een bepaald frame.
    // InputSubsystem::update() haalt per frame events op tot pollEvent() leeg teruggeeft;
    // elke lege poll is dus het einde van een frame.
    class ScriptedInputSource final : public platform::IInputSource
    {
    public:
        // frame 1 = het eerste frame.
        void scheduleEvent(int frame, platform::PlatformEvent event)
        {
            events[frame].push_back(std::move(event));
        }

        [[nodiscard]] std::optional<platform::PlatformEvent> pollEvent() override
        {
            const int frame = framesPolled + 1;
            if (auto found = events.find(frame); found != events.end() && !found->second.empty())
            {
                platform::PlatformEvent event = found->second.front();
                found->second.erase(found->second.begin());
                return event;
            }

            ++framesPolled;
            return std::nullopt;
        }

        void addNativeEventListener(platform::INativeEventListener* /*listener*/) override {}
        void removeNativeEventListener(platform::INativeEventListener* /*listener*/) override {}

    private:
        std::map<int, std::vector<platform::PlatformEvent>> events;
        int framesPolled{0};
    };
} // namespace engine::test
