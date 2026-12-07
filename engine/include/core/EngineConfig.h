#pragma once

#include "../utils/Size.h"

#include <cstdint>
#include <string>

namespace engine
{
    // Welke platform-backend de engine gebruikt voor venster, input en (later) renderer en audio.
    enum class PlatformBackend : std::uint8_t
    {
        SDL3,
        Headless,
    };

    enum class PhysicsBackend : std::uint8_t
    {
        Box2D,
        None,
    };

    enum class UIBackend : std::uint8_t
    {
        RmlUi,
        None,
    };

    enum class DebugBackend : std::uint8_t
    {
        ImGui,
        None,
    };

    // Alles wat de game bij het opstarten aan de engine meegeeft.
    // De composition root (EngineImpl) leidt hier de configuratie van de onderdelen uit af,
    // zoals de WindowConfig voor het venster.
    struct EngineConfig
    {
        static constexpr Size defaultWindowSize{1280, 720};
        static constexpr int defaultTargetFrameRate{60};
        static constexpr float defaultPhysicsTimeStep{1.0F / 60.0F};

        std::string appName{"Game"};
        Size windowSize{defaultWindowSize};
        bool fullscreen{false};
        bool resizable{true};
        bool vsync{true};

        int targetFrameRate{defaultTargetFrameRate};

        // Vaste tijdstap van de physics in seconden: zoveel simulatietijd rekent de physics per stap door,
        // los van de framerate. 1/60 betekent 60 physics-stappen per seconde.
        float physicsTimeStep{defaultPhysicsTimeStep};

        PlatformBackend platformBackend{PlatformBackend::SDL3};
        PhysicsBackend physicsBackend{PhysicsBackend::None};
        UIBackend uiBackend{UIBackend::None};
        DebugBackend debugBackend{DebugBackend::None};
    };
} // namespace engine
