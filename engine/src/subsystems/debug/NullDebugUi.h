#pragma once

#include "subsystems/debug/IDebugUi.h"

namespace engine::subsystems
{
    // Debug-UI die niets tekent. Voor DebugBackend::None, de Headless-backend en de unit tests.
    // Vangt nooit input af, zodat de game alle toetsen en muisknoppen krijgt.
    class NullDebugUi final : public IDebugUi
    {
    public:
        void beginFrame() override {}

        void endFrame() override {}

        void beginWindow(const std::string& /*title*/) override {}

        void beginOverlay(const std::string& /*title*/, OverlayCorner /*corner*/) override {}

        void endWindow() override {}

        void text(const std::string& /*text*/) override {}

        void plotLines(const std::string& /*label*/, std::span<const float> /*values*/) override {}

        bool button(const std::string& /*label*/) override
        {
            return false;
        }

        bool selectable(const std::string& /*label*/, bool /*selected*/) override
        {
            return false;
        }

        bool inputFloat(const std::string& /*label*/, float& /*value*/) override
        {
            return false;
        }

        bool inputText(const std::string& /*label*/, std::string& /*value*/) override
        {
            return false;
        }

        [[nodiscard]] bool wantsCaptureKeyboard() const override
        {
            return false;
        }

        [[nodiscard]] bool wantsCaptureMouse() const override
        {
            return false;
        }
    };
} // namespace engine::subsystems
