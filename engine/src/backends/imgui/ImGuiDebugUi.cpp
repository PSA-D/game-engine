#include "backends/imgui/ImGuiDebugUi.h"

#include "backends/imgui/ImGuiDebugUiFactory.h"
#include "platform/IInputSource.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include <stdexcept>
#include <string>

namespace engine::backends
{
    namespace
    {
        constexpr float overlayPadding{10.0F};
        constexpr float overlayBackgroundAlpha{0.35F};

        int resizeInputText(ImGuiInputTextCallbackData* data)
        {
            auto& value = *static_cast<std::string*>(data->UserData);
            value.resize(static_cast<std::size_t>(data->BufTextLen));
            data->Buf = value.data();
            return 0;
        }

        // Vast venster zonder rand, titel of scrollbalk dat niet reageert op muis of toetsenbord.
        constexpr ImGuiWindowFlags overlayFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                                                  ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav |
                                                  ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                                                  ImGuiWindowFlags_NoFocusOnAppearing;

        struct OverlayAnchor
        {
            ImVec2 position;
            ImVec2 pivot; // (0,0) = linksboven van het overlay-venster, (1,1) = rechtsonder
        };

        OverlayAnchor anchorFor(subsystems::OverlayCorner corner, const ImVec2& display)
        {
            const float left = overlayPadding;
            const float top = overlayPadding;
            const float right = display.x - overlayPadding;
            const float bottom = display.y - overlayPadding;

            switch (corner)
            {
            case subsystems::OverlayCorner::TopLeft:
                return {{left, top}, {0.0F, 0.0F}};
            case subsystems::OverlayCorner::TopRight:
                return {{right, top}, {1.0F, 0.0F}};
            case subsystems::OverlayCorner::BottomLeft:
                return {{left, bottom}, {0.0F, 1.0F}};
            case subsystems::OverlayCorner::BottomRight:
                return {{right, bottom}, {1.0F, 1.0F}};
            }

            return {{right, top}, {1.0F, 0.0F}};
        }
    } // namespace

    ImGuiDebugUi::ImGuiDebugUi(const platform::NativeHandles& handles, platform::IInputSource& inputSource)
        : inputSource(inputSource)
        , renderer(static_cast<SDL_Renderer*>(handles.renderer))
    {
        if (handles.window == nullptr || handles.renderer == nullptr)
            throw std::invalid_argument("ImGuiDebugUi heeft een SDL-venster en een SDL-renderer nodig");

        IMGUI_CHECKVERSION();
        context = ImGui::CreateContext();
        ImGui::SetCurrentContext(context);

        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr; // geen imgui.ini naast de exe
        io.LogFilename = nullptr;
        ImGui::StyleColorsDark();

        if (!ImGui_ImplSDL3_InitForSDLRenderer(static_cast<SDL_Window*>(handles.window), renderer))
        {
            ImGui::DestroyContext(context);
            throw std::runtime_error("ImGui: SDL3-backend kon niet starten");
        }

        if (!ImGui_ImplSDLRenderer3_Init(renderer))
        {
            ImGui_ImplSDL3_Shutdown();
            ImGui::DestroyContext(context);
            throw std::runtime_error("ImGui: SDLRenderer3-backend kon niet starten");
        }

        inputSource.addNativeEventListener(this);
    }

    ImGuiDebugUi::~ImGuiDebugUi()
    {
        inputSource.removeNativeEventListener(this);

        makeCurrent();
        if (frameActive)
            ImGui::EndFrame();

        ImGui_ImplSDLRenderer3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext(context);
    }

    void ImGuiDebugUi::beginFrame()
    {
        makeCurrent();
        if (frameActive)
            ImGui::EndFrame(); // vorige frame is nooit afgesloten: netjes afbreken

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        frameActive = true;
    }

    void ImGuiDebugUi::endFrame()
    {
        if (!frameActive)
            return;

        makeCurrent();
        ImGui::Render();
        // Tekent op de renderer van de engine, vóór RenderSubsystem::endFrame() (present).
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        frameActive = false;
    }

    void ImGuiDebugUi::beginWindow(const std::string& title)
    {
        ImGui::Begin(title.c_str());
    }

    void ImGuiDebugUi::beginOverlay(const std::string& title, subsystems::OverlayCorner corner)
    {
        const OverlayAnchor anchor = anchorFor(corner, ImGui::GetIO().DisplaySize);
        ImGui::SetNextWindowPos(anchor.position, ImGuiCond_Always, anchor.pivot);
        ImGui::SetNextWindowBgAlpha(overlayBackgroundAlpha);
        ImGui::Begin(title.c_str(), nullptr, overlayFlags);
    }

    void ImGuiDebugUi::endWindow()
    {
        ImGui::End();
    }

    void ImGuiDebugUi::text(const std::string& text)
    {
        ImGui::TextUnformatted(text.c_str());
    }

    void ImGuiDebugUi::plotLines(const std::string& label, std::span<const float> values)
    {
        ImGui::PlotLines(label.c_str(), values.data(), static_cast<int>(values.size()));
    }

    bool ImGuiDebugUi::button(const std::string& label)
    {
        return ImGui::Button(label.c_str());
    }

    bool ImGuiDebugUi::selectable(const std::string& label, bool selected)
    {
        return ImGui::Selectable(label.c_str(), selected);
    }

    bool ImGuiDebugUi::inputFloat(const std::string& label, float& value)
    {
        return ImGui::InputFloat(label.c_str(), &value);
    }

    bool ImGuiDebugUi::inputText(const std::string& label, std::string& value)
    {
        return ImGui::InputText(label.c_str(), value.data(), value.capacity() + 1,
                                ImGuiInputTextFlags_CallbackResize, resizeInputText, &value);
    }

    bool ImGuiDebugUi::wantsCaptureKeyboard() const
    {
        makeCurrent();
        return ImGui::GetIO().WantCaptureKeyboard;
    }

    bool ImGuiDebugUi::wantsCaptureMouse() const
    {
        makeCurrent();
        return ImGui::GetIO().WantCaptureMouse;
    }

    bool ImGuiDebugUi::onNativeEvent(const void* nativeEvent)
    {
        if (nativeEvent == nullptr)
            return false;

        makeCurrent();
        ImGui_ImplSDL3_ProcessEvent(static_cast<const SDL_Event*>(nativeEvent));
        return false; // nooit opeisen: de game krijgt elk event ook
    }

    void ImGuiDebugUi::makeCurrent() const noexcept
    {
        ImGui::SetCurrentContext(context);
    }

    std::unique_ptr<subsystems::IDebugUi> createImGuiDebugUi(const platform::NativeHandles& handles,
                                                             platform::IInputSource& inputSource)
    {
        return std::make_unique<ImGuiDebugUi>(handles, inputSource);
    }
} // namespace engine::backends
