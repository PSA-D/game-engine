#include "CompositionRoot.h"

#include "backends/box2d/Box2DPhysicsWorld.h"
#include "backends/imgui/ImGuiDebugUiFactory.h"
#include "backends/sdl3/SDL3PlatformFactory.h"
#include "core/EngineConfig.h"
#include "platform/headless/HeadlessPlatformFactory.h"
#include "subsystems/physics/NullPhysicsWorld.h"
#include "subsystems/debug/NullDebugUi.h"

#include <exception>
#include <iostream>
#include <stdexcept>

namespace engine::core
{
    platform::WindowConfig makeWindowConfig(const EngineConfig& config)
    {
        platform::WindowConfig windowConfig;
        windowConfig.title = config.appName;
        windowConfig.size = config.windowSize;
        windowConfig.fullscreen = config.fullscreen;
        windowConfig.resizable = config.resizable;
        windowConfig.vsync = config.vsync;
        return windowConfig;
    }

    std::unique_ptr<platform::IPlatformFactory> createPlatformFactory(PlatformBackend backend)
    {
        switch (backend)
        {
        case PlatformBackend::SDL3:
            return std::make_unique<backends::SDL3PlatformFactory>();
        case PlatformBackend::Headless:
            return std::make_unique<platform::HeadlessPlatformFactory>();
        }

        throw std::invalid_argument("Onbekende PlatformBackend");
    }

    std::unique_ptr<subsystems::IPhysicsWorld> createPhysicsWorld(const EngineConfig& config)
    {
        switch (config.physicsBackend)
        {
        case PhysicsBackend::None:
        {
            auto world = std::make_unique<subsystems::NullPhysicsWorld>();
            world->setGravity(config.physicsGravity);
            return world;
        }
        case PhysicsBackend::Box2D:
            return std::make_unique<backends::Box2DPhysicsWorld>(config.physicsGravity, config.physicsSubsteps);
        }

        throw std::invalid_argument("Onbekende PhysicsBackend");
    }

    std::unique_ptr<subsystems::IDebugUi> createDebugUi(DebugBackend backend,
                                                        const platform::NativeHandles& handles,
                                                        platform::IInputSource& inputSource)
    {
        switch (backend)
        {
        case DebugBackend::None:
            return std::make_unique<subsystems::NullDebugUi>();

        case DebugBackend::ImGui:
            if (handles.window != nullptr && handles.renderer != nullptr)
            {
                try
                {
                    if (auto imgui = backends::createImGuiDebugUi(handles, inputSource))
                        return imgui;

                    std::cerr << "[Debug] Engine is gebouwd zonder ImGui; debug-UI staat uit\n";
                }
                catch (const std::exception& error)
                {
                    std::cerr << "[Debug] ImGui kon niet starten (" << error.what() << "); debug-UI staat uit\n";
                }
            }
            return std::make_unique<subsystems::NullDebugUi>();
        }

        throw std::invalid_argument("Onbekende DebugBackend");
    }
} // namespace engine::core
