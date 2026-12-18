#pragma once

#include "platform/INativeEventListener.h"
#include "platform/NativeHandles.h"
#include "subsystems/debug/IDebugUi.h"

// Alleen forward declarations: buiten ImGuiDebugUi.cpp kent niemand ImGui of SDL.
struct ImGuiContext;
struct SDL_Renderer;

namespace engine::platform
{
    class IInputSource;
}

namespace engine::backends
{
    // Debug-UI met Dear ImGui, getekend met de SDL_Renderer van de engine.
    //
    // Levensduur: het venster, de renderer en de input source moeten langer leven dan dit object.
    // In EngineImpl is dat zo, omdat ze vóór het DebugSubsystem gedeclareerd zijn.
    //
    // Input: meldt zich in de constructor aan als native listener bij de input source, en in de
    // destructor weer af. onNativeEvent() geeft altijd false terug, dus de game krijgt alle events;
    // de overlay heeft NoInputs, gewone vensters kunnen wel input verwerken.
    class ImGuiDebugUi final : public subsystems::IDebugUi, public platform::INativeEventListener
    {
    public:
        // Gooit std::invalid_argument als handles geen venster of renderer bevat,
        // en std::runtime_error als de ImGui-backends niet kunnen starten.
        ImGuiDebugUi(const platform::NativeHandles& handles, platform::IInputSource& inputSource);
        ~ImGuiDebugUi() override;

        ImGuiDebugUi(const ImGuiDebugUi&) = delete;
        auto operator=(const ImGuiDebugUi&) -> ImGuiDebugUi& = delete;
        ImGuiDebugUi(ImGuiDebugUi&&) = delete;
        auto operator=(ImGuiDebugUi&&) -> ImGuiDebugUi& = delete;

        // IDebugUi
        void beginFrame() override;
        void endFrame() override;
        void beginWindow(const std::string& title) override;
        void beginOverlay(const std::string& title, subsystems::OverlayCorner corner) override;
        void endWindow() override;
        void text(const std::string& text) override;
        void plotLines(const std::string& label, std::span<const float> values) override;
        bool button(const std::string& label) override;
        bool selectable(const std::string& label, bool selected) override;
        bool inputFloat(const std::string& label, float& value) override;
        bool inputText(const std::string& label, std::string& value) override;
        [[nodiscard]] bool wantsCaptureKeyboard() const override;
        [[nodiscard]] bool wantsCaptureMouse() const override;

        // INativeEventListener
        bool onNativeEvent(const void* nativeEvent) override;

    private:
        void makeCurrent() const noexcept;

        platform::IInputSource& inputSource;
        SDL_Renderer* renderer{nullptr};
        ImGuiContext* context{nullptr};
        bool frameActive{false};
    };
} // namespace engine::backends
