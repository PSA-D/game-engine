#pragma once

#include "subsystems/debug/OverlayCorner.h"

#include <span>
#include <string>

namespace engine::subsystems
{
    // Waarmee debug-panels tekenen. Het debug-package kent alleen deze interface;
    // alleen de backend (ImGuiDebugUi) kent ImGui.
    //
    // Gebruik per frame: beginFrame() → (beginWindow()/beginOverlay() → text() ... → endWindow())* → endFrame().
    // Elke beginWindow() en beginOverlay() hoort bij precies één endWindow().
    class IDebugUi
    {
    public:
        IDebugUi() = default;
        virtual ~IDebugUi() = default;

        IDebugUi(const IDebugUi&) = delete;
        auto operator=(const IDebugUi&) -> IDebugUi& = delete;
        IDebugUi(IDebugUi&&) = delete;
        auto operator=(IDebugUi&&) -> IDebugUi& = delete;

        virtual void beginFrame() = 0;
        virtual void endFrame() = 0;

        virtual void beginWindow(const std::string& title) = 0;
        // Een vast venster zonder rand of titelbalk in een hoek, dat geen input afvangt.
        virtual void beginOverlay(const std::string& title, OverlayCorner corner) = 0;
        virtual void endWindow() = 0;

        virtual void text(const std::string& text) = 0;
        virtual void plotLines(const std::string& label, std::span<const float> values) = 0;
        // Geeft true bij activering; input-methoden geven true als de waarde is gewijzigd.
        // Selectable verandert de selectie niet zelf: de aanroeper beheert die toestand.
        virtual bool button(const std::string& label) = 0;
        virtual bool selectable(const std::string& label, bool selected) = 0;
        virtual bool inputFloat(const std::string& label, float& value) = 0;
        virtual bool inputText(const std::string& label, std::string& value) = 0;

        [[nodiscard]] virtual bool wantsCaptureKeyboard() const = 0;
        [[nodiscard]] virtual bool wantsCaptureMouse() const = 0;
    };
} // namespace engine::subsystems
