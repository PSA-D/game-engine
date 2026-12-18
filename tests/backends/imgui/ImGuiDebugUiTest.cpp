#include "backends/imgui/ImGuiDebugUi.h"

#include "platform/NativeHandles.h"
#include "subsystems/debug/OverlayCorner.h"
#include "support/FakeInputSource.h"

#include <SDL3/SDL.h>
#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
#include <string>

// Deze tests tekenen echt: SDL draait met de "offscreen"-videodriver en de software-renderer,
// zodat er geen scherm nodig is. Daarna worden de pixels van het beeld uitgelezen.

namespace engine::backends
{
    namespace
    {
        using subsystems::OverlayCorner;

        constexpr int windowWidth{320};
        constexpr int windowHeight{240};
        constexpr int cornerSize{40}; // vlak in elke hoek waarin de overlay moet (of juist niet mag) staan

        // Venster + software-renderer zonder echt scherm.
        class OffscreenSdl
        {
        public:
            OffscreenSdl()
            {
                SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
                if (!SDL_Init(SDL_INIT_VIDEO))
                    return;

                window = SDL_CreateWindow("ImGuiDebugUiTest", windowWidth, windowHeight, 0);
                if (window != nullptr)
                    renderer = SDL_CreateRenderer(window, SDL_SOFTWARE_RENDERER);
            }

            ~OffscreenSdl()
            {
                if (renderer != nullptr)
                    SDL_DestroyRenderer(renderer);
                if (window != nullptr)
                    SDL_DestroyWindow(window);
                SDL_Quit();
                SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
            }

            OffscreenSdl(const OffscreenSdl&) = delete;
            auto operator=(const OffscreenSdl&) -> OffscreenSdl& = delete;
            OffscreenSdl(OffscreenSdl&&) = delete;
            auto operator=(OffscreenSdl&&) -> OffscreenSdl& = delete;

            [[nodiscard]] bool ready() const noexcept
            {
                return renderer != nullptr;
            }

            [[nodiscard]] platform::NativeHandles handles() const noexcept
            {
                return {window, renderer};
            }

            [[nodiscard]] SDL_WindowID windowId() const noexcept
            {
                return SDL_GetWindowID(window);
            }

            void clearBlack() const
            {
                SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
                SDL_RenderClear(renderer);
            }

            // Eén frame zoals de engine het doet: clear → debug-UI → (present laten we weg).
            void frame(ImGuiDebugUi& ui, bool drawOverlay, OverlayCorner corner = OverlayCorner::TopRight) const
            {
                clearBlack();
                ui.beginFrame();
                if (drawOverlay)
                {
                    ui.beginOverlay("FPS", corner);
                    ui.text("FPS: 60 (16.7 ms)");
                    ui.endWindow();
                }
                ui.endFrame();
            }

            // true als er in het vlak (x, y, w, h) minstens één pixel niet zwart is.
            [[nodiscard]] bool hasContent(int x, int y, int w, int h) const
            {
                const SDL_Rect area{x, y, w, h};
                SDL_Surface* pixels = SDL_RenderReadPixels(renderer, &area);
                REQUIRE(pixels != nullptr);

                bool found = false;
                for (int py = 0; py < h && !found; ++py)
                {
                    for (int px = 0; px < w && !found; ++px)
                    {
                        Uint8 r = 0;
                        Uint8 g = 0;
                        Uint8 b = 0;
                        Uint8 a = 0;
                        if (SDL_ReadSurfacePixel(pixels, px, py, &r, &g, &b, &a))
                            found = (r | g | b) != 0;
                    }
                }

                SDL_DestroySurface(pixels);
                return found;
            }

            [[nodiscard]] bool topLeft() const
            {
                return hasContent(0, 0, cornerSize, cornerSize);
            }

            [[nodiscard]] bool topRight() const
            {
                return hasContent(windowWidth - cornerSize, 0, cornerSize, cornerSize);
            }

            [[nodiscard]] bool bottomLeft() const
            {
                return hasContent(0, windowHeight - cornerSize, cornerSize, cornerSize);
            }

            [[nodiscard]] bool bottomRight() const
            {
                return hasContent(windowWidth - cornerSize, windowHeight - cornerSize, cornerSize, cornerSize);
            }

            [[nodiscard]] bool anything() const
            {
                return hasContent(0, 0, windowWidth, windowHeight);
            }

        private:
            SDL_Window* window{nullptr};
            SDL_Renderer* renderer{nullptr};
        };

        // ImGui past de grootte van een AlwaysAutoResize-venster pas na het eerste frame aan;
        // daarom tekenen de tests een paar frames voordat ze kijken.
        constexpr int warmUpFrames{3};

        void drawFrames(const OffscreenSdl& sdl, ImGuiDebugUi& ui, OverlayCorner corner = OverlayCorner::TopRight)
        {
            for (int i = 0; i < warmUpFrames; ++i)
                sdl.frame(ui, true, corner);
        }
    } // namespace

    TEST_CASE("ImGuiDebugUi zonder venster of renderer gooit invalid_argument", "[backend][imgui]")
    {
        testing::FakeInputSource source;

        CHECK_THROWS_AS(ImGuiDebugUi(platform::NativeHandles{}, source), std::invalid_argument);
        CHECK(source.getListeners().empty());
    }

    TEST_CASE("ImGuiDebugUi meldt zich aan en af als native listener", "[backend][imgui]")
    {
        const OffscreenSdl sdl;
        if (!sdl.ready())
            SKIP("SDL offscreen-driver niet beschikbaar: " << SDL_GetError());

        testing::FakeInputSource source;
        {
            ImGuiDebugUi ui{sdl.handles(), source};
            REQUIRE(source.getListeners().size() == 1);
            CHECK(source.getListeners().front() == &ui);
        }
        CHECK(source.getListeners().empty());
    }

    TEST_CASE("ImGuiDebugUi tekent de FPS-overlay rechtsboven", "[backend][imgui]")
    {
        const OffscreenSdl sdl;
        if (!sdl.ready())
            SKIP("SDL offscreen-driver niet beschikbaar: " << SDL_GetError());

        testing::FakeInputSource source;
        ImGuiDebugUi ui{sdl.handles(), source};

        drawFrames(sdl, ui);

        CHECK(sdl.topRight());
        CHECK_FALSE(sdl.topLeft());
        CHECK_FALSE(sdl.bottomLeft());
        CHECK_FALSE(sdl.bottomRight());
    }

    TEST_CASE("ImGuiDebugUi zet de overlay in de gevraagde hoek", "[backend][imgui]")
    {
        const OffscreenSdl sdl;
        if (!sdl.ready())
            SKIP("SDL offscreen-driver niet beschikbaar: " << SDL_GetError());

        testing::FakeInputSource source;
        ImGuiDebugUi ui{sdl.handles(), source};

        SECTION("linksboven")
        {
            drawFrames(sdl, ui, OverlayCorner::TopLeft);
            CHECK(sdl.topLeft());
            CHECK_FALSE(sdl.topRight());
        }

        SECTION("linksonder")
        {
            drawFrames(sdl, ui, OverlayCorner::BottomLeft);
            CHECK(sdl.bottomLeft());
            CHECK_FALSE(sdl.topRight());
        }

        SECTION("rechtsonder")
        {
            drawFrames(sdl, ui, OverlayCorner::BottomRight);
            CHECK(sdl.bottomRight());
            CHECK_FALSE(sdl.topLeft());
        }
    }

    TEST_CASE("ImGuiDebugUi: overlay verdwijnt en komt terug, meerdere keren", "[backend][imgui]")
    {
        const OffscreenSdl sdl;
        if (!sdl.ready())
            SKIP("SDL offscreen-driver niet beschikbaar: " << SDL_GetError());

        testing::FakeInputSource source;
        ImGuiDebugUi ui{sdl.handles(), source};

        for (int round = 0; round < 3; ++round)
        {
            drawFrames(sdl, ui);
            CHECK(sdl.topRight());

            sdl.frame(ui, false);
            CHECK_FALSE(sdl.anything());
        }
    }

    TEST_CASE("ImGuiDebugUi laat input door aan de game", "[backend][imgui]")
    {
        const OffscreenSdl sdl;
        if (!sdl.ready())
            SKIP("SDL offscreen-driver niet beschikbaar: " << SDL_GetError());

        testing::FakeInputSource source;
        ImGuiDebugUi ui{sdl.handles(), source};
        drawFrames(sdl, ui);

        SECTION("F3 wordt niet opgeëist")
        {
            SDL_Event keyDown{};
            keyDown.type = SDL_EVENT_KEY_DOWN;
            keyDown.key.windowID = sdl.windowId();
            keyDown.key.key = SDLK_F3;
            keyDown.key.scancode = SDL_SCANCODE_F3;
            keyDown.key.down = true;

            CHECK_FALSE(ui.onNativeEvent(&keyDown));
        }

        SECTION("muis boven de overlay wordt niet opgeëist")
        {
            SDL_Event motion{};
            motion.type = SDL_EVENT_MOUSE_MOTION;
            motion.motion.windowID = sdl.windowId();
            motion.motion.x = static_cast<float>(windowWidth - 15);
            motion.motion.y = 15.0F;

            CHECK_FALSE(ui.onNativeEvent(&motion));
            drawFrames(sdl, ui);
            CHECK_FALSE(ui.wantsCaptureMouse());
        }

        CHECK_FALSE(ui.wantsCaptureKeyboard());
        CHECK_FALSE(ui.onNativeEvent(nullptr));
    }

    TEST_CASE("ImGuiDebugUi: endFrame zonder beginFrame doet niets", "[backend][imgui]")
    {
        const OffscreenSdl sdl;
        if (!sdl.ready())
            SKIP("SDL offscreen-driver niet beschikbaar: " << SDL_GetError());

        testing::FakeInputSource source;
        ImGuiDebugUi ui{sdl.handles(), source};

        CHECK_NOTHROW(ui.endFrame());
        CHECK_NOTHROW(ui.endFrame());
        CHECK_NOTHROW(sdl.frame(ui, true));
    }

    TEST_CASE("ImGuiDebugUi tekent interactieve controls zonder input", "[backend][imgui]")
    {
        const OffscreenSdl sdl;
        if (!sdl.ready())
            SKIP("SDL offscreen-driver niet beschikbaar: " << SDL_GetError());

        testing::FakeInputSource source;
        ImGuiDebugUi ui{sdl.handles(), source};
        float number = 42.0F;
        std::string value(512, 'x');

        for (int frame = 0; frame < 2; ++frame)
        {
            sdl.clearBlack();
            ui.beginFrame();
            ui.beginWindow("controls");
            CHECK_FALSE(ui.button("button"));
            CHECK_FALSE(ui.selectable("selected", true));
            CHECK_FALSE(ui.selectable("unselected", false));
            CHECK_FALSE(ui.inputFloat("number", number));
            CHECK_FALSE(ui.inputText("value", value));
            ui.endWindow();
            ui.endFrame();
        }

        CHECK(number == 42.0F);
        CHECK(value == std::string(512, 'x'));
        CHECK(sdl.anything());
    }

    TEST_CASE("ImGuiDebugUi kan na elkaar opnieuw aangemaakt worden", "[backend][imgui]")
    {
        const OffscreenSdl sdl;
        if (!sdl.ready())
            SKIP("SDL offscreen-driver niet beschikbaar: " << SDL_GetError());

        testing::FakeInputSource source;
        for (int i = 0; i < 2; ++i)
        {
            ImGuiDebugUi ui{sdl.handles(), source};
            drawFrames(sdl, ui);
            CHECK(sdl.topRight());
        }
        CHECK(source.getListeners().empty());
    }
} // namespace engine::backends
