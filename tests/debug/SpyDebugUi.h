#pragma once

#include "subsystems/debug/IDebugUi.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

namespace engine::testing
{
    // IDebugUi die elke aanroep als tekst bewaart, zodat een test kan controleren wat er getekend is.
    // Voorbeelden: "beginFrame", "beginOverlay:FPS:TopRight", "text:FPS: 60 (16.7 ms)", "endWindow".
    class SpyDebugUi final : public subsystems::IDebugUi
    {
    public:
        void beginFrame() override
        {
            calls.emplace_back("beginFrame");
        }

        void endFrame() override
        {
            calls.emplace_back("endFrame");
        }

        void beginWindow(const std::string& title) override
        {
            calls.push_back("beginWindow:" + title);
        }

        void beginOverlay(const std::string& title, subsystems::OverlayCorner corner) override
        {
            calls.push_back("beginOverlay:" + title + ":" + toString(corner));
        }

        void endWindow() override
        {
            calls.emplace_back("endWindow");
        }

        void text(const std::string& text) override
        {
            calls.push_back("text:" + text);
        }

        void plotLines(const std::string& label, std::span<const float> /*values*/) override
        {
            calls.push_back("plotLines:" + label);
        }

        bool button(const std::string& label) override
        {
            calls.push_back("button:" + label);
            return false;
        }

        bool selectable(const std::string& label, bool /*selected*/) override
        {
            calls.push_back("selectable:" + label);
            return false;
        }

        bool inputFloat(const std::string& label, float& /*value*/) override
        {
            calls.push_back("inputFloat:" + label);
            return false;
        }

        bool inputText(const std::string& label, std::string& /*value*/) override
        {
            calls.push_back("inputText:" + label);
            return false;
        }

        [[nodiscard]] bool wantsCaptureKeyboard() const override
        {
            return captureKeyboard;
        }

        [[nodiscard]] bool wantsCaptureMouse() const override
        {
            return captureMouse;
        }

        void clear()
        {
            calls.clear();
        }

        // Aantal aanroepen die met dit voorvoegsel beginnen (bijv. "beginOverlay").
        [[nodiscard]] std::ptrdiff_t count(const std::string& prefix) const
        {
            return std::ranges::count_if(calls,
                                         [&prefix](const std::string& call) { return call.starts_with(prefix); });
        }

        [[nodiscard]] bool drewOverlay() const
        {
            return count("beginOverlay") > 0;
        }

        std::vector<std::string> calls;
        bool captureKeyboard{false};
        bool captureMouse{false};

    private:
        static std::string toString(subsystems::OverlayCorner corner)
        {
            switch (corner)
            {
            case subsystems::OverlayCorner::TopLeft:
                return "TopLeft";
            case subsystems::OverlayCorner::TopRight:
                return "TopRight";
            case subsystems::OverlayCorner::BottomLeft:
                return "BottomLeft";
            case subsystems::OverlayCorner::BottomRight:
                return "BottomRight";
            }
            return "?";
        }
    };
} // namespace engine::testing
