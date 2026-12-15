#pragma once

#include "subsystems/debug/DebugPanel.h"

#include <string>

namespace engine::subsystems
{
    // Houdt de framerate bij en tekent die als overlay rechtsboven.
    //
    // Meting: de frames en de verstreken (ongeschaalde) tijd worden opgeteld. Zodra er
    // refreshInterval seconden voorbij zijn, wordt fps = frames / tijd en beginnen de tellers opnieuw.
    // Zo springt het getal niet elk frame heen en weer. Vóór de eerste verversing is getFps() 0.
    class FpsCounter : public DebugPanel
    {
    public:
        static constexpr const char* panelName{"FPS"};
        static constexpr float defaultRefreshInterval{0.25F};

        FpsCounter() = default;
        explicit FpsCounter(float refreshInterval);

        [[nodiscard]] std::string getName() const override;
        void update(float deltaTime) override;
        void draw(IDebugUi& ui) override;

        [[nodiscard]] float getFps() const noexcept;

        [[nodiscard]] std::string getText() const;

    private:
        float fps{0.0F};
        float accumulated{0.0F};
        int frameCount{0};
        float refreshInterval{defaultRefreshInterval};
    };
} // namespace engine::subsystems
