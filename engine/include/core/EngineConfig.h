#pragma once

#include "../utils/KeyCode.h"
#include "../utils/Size.h"
#include "../utils/Vector2.h"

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

    // Welke physicswereld de engine gebruikt. None simuleert niets (alleen voor tests of games zonder physics).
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
        static constexpr Vector2 defaultPhysicsGravity{0.0F, 9.81F};
        static constexpr int defaultPhysicsSubsteps{4};

        std::string appName{"Game"};
        Size windowSize{defaultWindowSize};
        bool fullscreen{false};
        bool resizable{true};
        bool vsync{true};

        int targetFrameRate{defaultTargetFrameRate};

        // Vaste tijdstap van de physics in seconden: zoveel simulatietijd rekent de physics per stap door,
        // los van de framerate. 1/60 betekent 60 physics-stappen per seconde.
        float physicsTimeStep{defaultPhysicsTimeStep};

        // Zwaartekracht in engine-units per seconde². De y-as wijst naar beneden, zoals schermcoördinaten.
        // Gebruik je bijvoorbeeld 32 engine-units per meter, dan is "aardse" zwaartekracht {0, 9.81 * 32}.
        Vector2 physicsGravity{defaultPhysicsGravity};

        // Alleen voor Box2D: hoe vaak één physics-step intern wordt opgedeeld (meer = stabieler, maar trager).
        int physicsSubsteps{defaultPhysicsSubsteps};

        PlatformBackend platformBackend{PlatformBackend::SDL3};
        PhysicsBackend physicsBackend{PhysicsBackend::Box2D};
        UIBackend uiBackend{UIBackend::None};
        DebugBackend debugBackend{DebugBackend::None};
        KeyCode debugToggleKey{KeyCode::F3};
    };
} // namespace engine
