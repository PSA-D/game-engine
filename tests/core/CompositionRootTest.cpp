#include "core/CompositionRoot.h"

#include "core/EngineConfig.h"
#include "platform/IWindow.h"
#include "platform/headless/HeadlessInputSource.h"
#include "subsystems/debug/NullDebugUi.h"
#include "utils/Size.h"

#include <catch2/catch_test_macros.hpp>

namespace engine::core
{
    TEST_CASE("makeWindowConfig neemt alle vensterinstellingen over uit de EngineConfig", "[unit][core]")
    {
        EngineConfig config;
        config.appName = "Dungeon Crawler";
        config.windowSize = {800, 600};
        config.fullscreen = true;
        config.resizable = false;
        config.vsync = false;

        const platform::WindowConfig windowConfig = makeWindowConfig(config);

        CHECK(windowConfig.title == "Dungeon Crawler");
        CHECK(windowConfig.size == Size{800, 600});
        CHECK(windowConfig.fullscreen);
        CHECK_FALSE(windowConfig.resizable);
        CHECK_FALSE(windowConfig.vsync);
    }

    TEST_CASE("makeWindowConfig gebruikt de standaardwaarden van een lege EngineConfig", "[unit][core]")
    {
        const platform::WindowConfig windowConfig = makeWindowConfig(EngineConfig{});

        CHECK(windowConfig.title == "Game");
        CHECK(windowConfig.size == Size{1280, 720});
        CHECK_FALSE(windowConfig.fullscreen);
        CHECK(windowConfig.resizable);
        CHECK(windowConfig.vsync);
    }

    TEST_CASE("createPlatformFactory(Headless) maakt een venster met titel en size uit de config", "[unit][core]")
    {
        EngineConfig config;
        config.appName = "Headless";
        config.windowSize = {640, 480};

        const auto factory = createPlatformFactory(PlatformBackend::Headless);
        REQUIRE(factory != nullptr);

        const auto window = factory->createWindow(makeWindowConfig(config));
        REQUIRE(window != nullptr);

        CHECK(window->getTitle() == "Headless");
        CHECK(window->getSize() == Size{640, 480});
    }

    TEST_CASE("createDebugUi(None) geeft een NullDebugUi", "[unit][core][debug]")
    {
        platform::HeadlessInputSource source;

        const auto ui = createDebugUi(DebugBackend::None, {}, source);

        REQUIRE(ui != nullptr);
        CHECK(dynamic_cast<subsystems::NullDebugUi*>(ui.get()) != nullptr);
        CHECK_FALSE(ui->wantsCaptureKeyboard());
        CHECK_FALSE(ui->wantsCaptureMouse());
    }

    TEST_CASE("createDebugUi(ImGui) zonder venster of renderer valt terug op NullDebugUi", "[unit][core][debug]")
    {
        // Zo draait het bij de Headless-backend: NullRenderer geeft lege handles.
        platform::HeadlessInputSource source;

        const auto ui = createDebugUi(DebugBackend::ImGui, {}, source);

        REQUIRE(ui != nullptr);
        CHECK(dynamic_cast<subsystems::NullDebugUi*>(ui.get()) != nullptr);
    }

    TEST_CASE("Headless-renderer geeft lege handles, dus geen ImGui", "[unit][core][debug]")
    {
        EngineConfig config;
        config.debugBackend = DebugBackend::ImGui;
        const auto factory = createPlatformFactory(PlatformBackend::Headless);
        const auto window = factory->createWindow(makeWindowConfig(config));
        const auto renderer = factory->createRenderer(*window);
        const auto source = factory->createInputSource(*window);

        const auto ui = createDebugUi(config.debugBackend, renderer->getNativeHandles(), *source);

        CHECK(dynamic_cast<subsystems::NullDebugUi*>(ui.get()) != nullptr);
    }

    TEST_CASE("EngineConfig gebruikt standaard F3 als debug-toets", "[unit][core][debug]")
    {
        const EngineConfig config;

        CHECK(config.debugToggleKey == KeyCode::F3);
    }
} // namespace engine::core
