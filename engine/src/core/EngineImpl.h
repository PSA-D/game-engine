#pragma once

#include "ComponentRegistry.h"
#include "EngineLoopPhases.h"
#include "GameLoop.h"
#include "SteadyClock.h"
#include "core/EngineConfig.h"
#include "core/GameLoop.h"
#include "facades/PersistenceFacade.h"
#include "platform/IAudioBackend.h"
#include "platform/IImageLoader.h"
#include "platform/IInputSource.h"
#include "platform/IPlatformFactory.h"
#include "platform/IPlatformPaths.h"
#include "platform/IRenderer.h"
#include "platform/IWindow.h"
#include "runtime/SceneManager.h"
#include "subsystems/ai/AISubsystem.h"
#include "subsystems/animation/AnimationSubsystem.h"
#include "subsystems/assets/AssetManager.h"
#include "subsystems/audio/AudioSubsystem.h"
#include "subsystems/debug/DebugSubsystem.h"
#include "subsystems/editor/LevelEditor.h"
#include "subsystems/input/InputSubsystem.h"
#include "subsystems/persistence/PersistenceSubsystem.h"
#include "subsystems/physics/PhysicsSubsystem.h"
#include "subsystems/render/RenderSubsystem.h"
#include "subsystems/ui/UISubsystem.h"

#include <memory>

namespace engine
{
    // De composition root: maakt alle onderdelen van de engine aan en koppelt ze.
    // Dit is de enige plek die alle backends en subsystemen kent.
    class EngineImpl
    {
    public:
        explicit EngineImpl(const EngineConfig& config);
        ~EngineImpl();

        EngineImpl(const EngineImpl&) = delete;
        auto operator=(const EngineImpl&) -> EngineImpl& = delete;
        EngineImpl(EngineImpl&&) = delete;
        auto operator=(EngineImpl&&) -> EngineImpl& = delete;

        void run();
        [[nodiscard]] SceneManager& getSceneManager() noexcept;
        [[nodiscard]] subsystems::AISubsystem& getAISubsystem() noexcept;

    private:
        // ┌──────────────────────────────────────────────────────────────────────┐
        // │ REGEL: volgorde van declareren = volgorde van aanmaken.              │
        // │ C++ vernietigt members in OMGEKEERDE volgorde, dus afsluiten gaat    │
        // │ vanzelf goed. Zet een nieuw onderdeel altijd ONDER alles waar het    │
        // │ van afhangt, en voeg het op dezelfde plek toe in de init-lijst.      │
        // └──────────────────────────────────────────────────────────────────────┘

        // 1. Platform
        std::unique_ptr<platform::IPlatformFactory> factory;
        std::unique_ptr<platform::IWindow> window;
        std::unique_ptr<platform::IRenderer> renderer;
        std::unique_ptr<platform::IInputSource> inputSource;
        std::unique_ptr<platform::IAudioBackend> audioBackend;
        std::unique_ptr<platform::IPlatformPaths> paths;
        std::unique_ptr<platform::IImageLoader> imageLoader;

        // 2. Subsystemen, in de volgorde van het KD
        subsystems::assets::AssetManager assets;
        subsystems::InputSubsystem input;
        subsystems::PhysicsSubsystem physics;
        subsystems::RenderSubsystem render;
        subsystems::AudioSubsystem audio;
        subsystems::AnimationSubsystem animation;
        subsystems::UISubsystem ui;
        subsystems::AISubsystem ai;
        ComponentRegistry componentRegistry;
        subsystems::PersistenceSubsystem persistence;
        subsystems::LevelEditor editor;
        subsystems::DebugSubsystem debug;

        // 3. SceneManager + GameLoop
        EventBus eventBus;
        SceneManager sceneManager;
        SteadyClock clock;
        EngineLoopPhases phases; // koppelt de vier fasen van de GameLoop aan de subsystemen hierboven
        GameLoop gameLoop;
    };
} // namespace engine
