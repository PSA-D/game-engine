cmake_minimum_required(VERSION 3.25)

find_package(SDL3 CONFIG REQUIRED)
find_package(SDL3_mixer CONFIG REQUIRED)

find_package(ZLIB REQUIRED)
if (NOT TARGET ZLIB::ZLIB)
    add_library(ZLIB::ZLIB UNKNOWN IMPORTED GLOBAL)
    if (ZLIB_LIBRARY_RELEASE)
        set_target_properties(ZLIB::ZLIB PROPERTIES
                IMPORTED_LOCATION "${ZLIB_LIBRARY_RELEASE}"
        )
    elseif (ZLIB_LIBRARY)
        set_target_properties(ZLIB::ZLIB PROPERTIES
                IMPORTED_LOCATION "${ZLIB_LIBRARY}"
        )
    endif ()
    if (ZLIB_INCLUDE_DIR)
        set_target_properties(ZLIB::ZLIB PROPERTIES
                INTERFACE_INCLUDE_DIRECTORIES "${ZLIB_INCLUDE_DIR}"
        )
    endif ()
endif ()

find_package(SDL3_image CONFIG REQUIRED)
find_package(SDL3_mixer CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

# ImGui is optioneel: het zit in de vcpkg-feature "platform-backends", die CI uitzet.
# Zonder ImGui gebruikt de engine altijd NullDebugUi (zie ImGuiDebugUiFactory.h).
find_package(imgui CONFIG QUIET)

add_library(engine STATIC
        # Publieke headers (voor de game)
        include/core/Engine.h
        include/core/EngineConfig.h
        include/assets/TextureData.h
        include/facades/Time.h
        include/facades/AssetsFacade.h
        include/facades/InputFacade.h
        include/facades/AudioFacade.h
        include/facades/PersistenceFacade.h
        include/runtime/AudioCategory.h

        include/runtime/Component.h
        include/runtime/DataNode.h
        include/runtime/GameObject.h
        include/runtime/IKeyListener.h
        include/runtime/IMouseListener.h
        include/runtime/Level.h
        include/runtime/Region.h
        include/runtime/Scene.h
        include/runtime/Transform.h
        include/runtime/SceneManager.h
        include/runtime/EventBus.h
        include/runtime/Subscription.h
        include/runtime/BehaviourScript.h
        include/runtime/LoadingScene.h
        include/runtime/AudioSource.h
        include/runtime/PlaybackState.h
        include/runtime/AssetHandles.h
        include/runtime/SpriteRenderer.h
        include/runtime/Camera.h
        include/runtime/Animator.h



        include/utils/AssetHandle.h
        include/utils/BodyType.h
        include/utils/Color.h
        include/utils/Easing.h
        include/utils/Interpolator.h
        include/utils/KeyCode.h
        include/utils/Matrix.h
        include/utils/MouseButton.h
        include/utils/Rect.h
        include/utils/Size.h
        include/utils/Vector2.h

        # AI: publieke headers
        include/subsystems/ai/AgentBehavior.h
        include/subsystems/ai/AgentBehaviour.h
        include/subsystems/ai/AgentDesc.h
        include/subsystems/ai/AgentHandle.h
        include/subsystems/ai/AiAgent.h
        include/subsystems/ai/AISubsystem.h
        include/subsystems/ai/FollowTarget.h
        include/subsystems/ai/IPathFinder.h
        include/subsystems/ai/NavAgent.h
        include/subsystems/ai/NavGraph.h
        include/subsystems/ai/PathResult.h
        include/subsystems/ai/StateMachine.h

        # Core
        src/core/CompositionRoot.cpp
        src/core/CompositionRoot.h
        src/core/Engine.cpp
        src/core/EngineImpl.cpp
        src/core/EngineImpl.h
        src/core/EngineLoopPhases.cpp
        src/core/EngineLoopPhases.h
        src/core/FrameLimiter.cpp
        src/core/FrameLimiter.h
        src/core/FrameTimer.cpp
        src/core/FrameTimer.h
        src/core/GameLoop.cpp
        src/core/GameLoop.h
        src/core/IClock.h
        src/core/IGameLoopPhases.h
        src/core/SteadyClock.h
        src/core/ComponentRegistry.cpp
        src/core/ComponentRegistry.h

        # Facades
        src/core/facades/Time.cpp
        src/core/facades/InputFacade.cpp
        src/core/facades/InputFacadeBinding.h
        src/core/facades/PersistenceFacade.cpp
        src/core/facades/PersistenceFacadeBinding.h
        src/core/facades/AudioBinding.h
        src/core/facades/AudioBinding.cpp
        src/core/facades/AudioFacade.cpp
        src/core/facades/AssetsFacade.cpp
        src/core/facades/AssetsFacadeBinding.h



        # Runtime
        src/runtime/Component.cpp
        src/runtime/GameObject.cpp
        src/runtime/Level.cpp
        src/runtime/Region.cpp
        src/runtime/Scene.cpp
        src/runtime/Transform.cpp
        src/runtime/EventBus.cpp
        src/runtime/Subscription.cpp
        src/runtime/SceneManager.cpp
        src/runtime/BehaviourScript.cpp
        src/runtime/AudioSource.cpp
        src/runtime/Animator.cpp

        src/runtime/SpriteRenderer.cpp

        # Platform
        src/platform/DrawParams.h
        src/platform/Events.h
        src/platform/IAudioBackend.h
        src/platform/IAudioClip.h
        src/platform/ImageData.h
        src/platform/IInputSource.h
        src/platform/IImageLoader.h
        src/platform/INativeEventListener.h
        src/platform/AudioData.h
        src/platform/VoiceHandle.h
        src/platform/IPlatformFactory.h
        src/platform/IPlatformPaths.h
        src/platform/IRenderer.h
        src/platform/ITexture.h
        src/platform/IWindow.h
        src/platform/NativeHandles.h
        src/platform/WindowConfig.h
        src/platform/headless/HeadlessInputSource.cpp
        src/platform/headless/HeadlessInputSource.h
        src/platform/headless/HeadlessPlatformFactory.cpp
        src/platform/headless/HeadlessPlatformFactory.h
        src/platform/headless/HeadlessWindow.cpp
        src/platform/headless/HeadlessWindow.h
        src/platform/headless/NullAudioBackend.h
        src/platform/headless/NullRenderer.h

        # Backends
        src/backends/imgui/ImGuiDebugUiFactory.h
        src/backends/null/NullRenderer.cpp
        src/backends/null/NullRenderer.h
        src/backends/sdl3/SDL3InputSource.cpp
        src/backends/sdl3/SDL3InputSource.h
        src/backends/sdl3/SDL3ImageLoader.cpp
        src/backends/sdl3/SDL3ImageLoader.h
        src/backends/sdl3/SDL3KeyMap.cpp
        src/backends/sdl3/SDL3KeyMap.h
        src/backends/sdl3/SDL3Renderer.cpp
        src/backends/sdl3/SDL3Renderer.h
        src/backends/sdl3/SDL3PlatformFactory.cpp
        src/backends/sdl3/SDL3PlatformFactory.h
        src/backends/sdl3/SDL3Window.h
        src/backends/sdl3/SDL3Window.cpp
        src/backends/sdl3/SDL3AudioClip.cpp
        src/backends/sdl3/SDL3AudioClip.h
        src/backends/sdl3/SDL3MixerAudio.cpp
        src/backends/sdl3/SDL3MixerAudio.h
        src/backends/sdl3/VoiceSlot.h
        src/backends/sdl3/SDL3PlatformPaths.cpp
        src/backends/sdl3/SDL3PlatformPaths.h
        src/backends/sdl3/SDL3Renderer.h
        src/backends/sdl3/SDL3Renderer.cpp

        # Subsystems: input
        src/subsystems/input/ActionMapper.h
        src/subsystems/input/ActionMapper.cpp
        src/subsystems/input/Bindings.h
        src/subsystems/input/InputHandler.cpp
        src/subsystems/input/InputHandler.h
        src/subsystems/input/InputState.h
        src/subsystems/input/InputSubsystem.h
        src/subsystems/input/InputSubsystem.cpp
        src/subsystems/input/InputSubsystem.h
        src/subsystems/input/InputTrigger.h
        src/subsystems/input/ListenersList.h
        src/subsystems/input/commands/FunctionCommand.h
        src/subsystems/input/commands/ICommand.h

        # Subsystems: assets
        src/subsystems/assets/AssetCache.h
        src/subsystems/assets/AssetManager.h
        src/subsystems/assets/AnimationClip.h
        src/subsystems/assets/AudioClipProxy.h
        src/subsystems/assets/SpriteSheet.h
        src/subsystems/assets/TextureProxy.h
        src/subsystems/assets/AssetManager.cpp
        src/subsystems/assets/AnimationClip.cpp
        src/subsystems/assets/AudioClipProxy.cpp
        src/subsystems/assets/SpriteSheet.cpp
        src/subsystems/assets/TextureProxy.cpp

        # Subsystems: animation
        src/subsystems/animation/ITween.h
        src/subsystems/animation/Tween.h
        src/subsystems/animation/TweenHandle.h
        src/subsystems/animation/TweenSlot.h
        src/subsystems/animation/AnimationSubsystem.cpp
        src/subsystems/animation/AnimationSubsystem.h


        # Subsystems: persistence
        src/subsystems/persistence/GameData.h
        src/subsystems/persistence/ISaveStrategy.h
        src/subsystems/persistence/JsonSaveStrategy.cpp
        src/subsystems/persistence/JsonSaveStrategy.h
        src/subsystems/persistence/LevelSerializer.cpp
        src/subsystems/persistence/PersistenceError.h
        src/subsystems/persistence/PersistenceSubsystem.cpp
        src/subsystems/persistence/PersistenceSubsystem.h

        # Subsystems: Render
        src/subsystems/render/RenderSubsystem.cpp
        src/subsystems/render/Culler.cpp
        src/subsystems/render/RenderQueue.cpp
        src/subsystems/render/CameraView.h
        src/subsystems/render/Culler.h
        src/subsystems/render/RenderItem.h
        src/subsystems/render/RenderQueue.h

        # Subsystems: audio
        src/subsystems/audio/AudioSubsystem.h
        src/subsystems/audio/AudioSubsystem.cpp
        src/subsystems/audio/MusicInstance.h
        src/subsystems/audio/ActiveSfx.h
        src/subsystems/audio/MusicController.cpp
        src/subsystems/audio/MusicController.h
        src/subsystems/audio/SfxPlayer.cpp
        src/subsystems/audio/SfxPlayer.h

        # Subsystems: Assets
        src/subsystems/assets/AssetCache.h
        src/subsystems/assets/AssetManager.h
        src/subsystems/assets/AnimationClip.h
        src/subsystems/assets/AudioClipProxy.h
        src/subsystems/assets/SpriteSheet.h
        src/subsystems/assets/TextureProxy.h
        src/subsystems/assets/AssetManager.cpp
        src/subsystems/assets/AnimationClip.cpp
        src/subsystems/assets/AudioClipProxy.cpp
        src/subsystems/assets/SpriteSheet.cpp
        src/subsystems/assets/TextureProxy.cpp
        src/runtime/Animator.cpp
        src/runtime/SpriteRenderer.cpp

        # Platform
        src/platform/DrawParams.h
        src/platform/Events.h
        src/platform/IAudioBackend.h
        src/platform/IAudioClip.h
        src/platform/ImageData.h
        src/platform/IInputSource.h
        src/platform/IImageLoader.h
        src/platform/INativeEventListener.h
        src/platform/IPlatformFactory.h
        src/platform/IPlatformPaths.h
        src/platform/IRenderer.h
        src/platform/ITexture.h
        src/platform/IWindow.h
        src/platform/NativeHandles.h
        src/platform/WindowConfig.h

        # Backends
        src/backends/null/NullRenderer.cpp
        src/backends/null/NullRenderer.h
        src/backends/sdl3/SDL3InputSource.cpp
        src/backends/sdl3/SDL3InputSource.h
        src/backends/sdl3/SDL3ImageLoader.cpp
        src/backends/sdl3/SDL3ImageLoader.h
        src/backends/sdl3/SDL3KeyMap.cpp
        src/backends/sdl3/SDL3KeyMap.h
        src/backends/sdl3/SDL3Renderer.cpp
        src/backends/sdl3/SDL3Renderer.h
        src/backends/sdl3/SDL3PlatformFactory.cpp
        src/backends/sdl3/SDL3PlatformFactory.h
        src/backends/sdl3/SDL3Window.h
        src/backends/sdl3/SDL3Window.cpp
        src/backends/sdl3/SDL3PlatformPaths.cpp
        src/backends/sdl3/SDL3PlatformPaths.h

        # Subsystems: input
        src/subsystems/input/Bindings.h
        src/subsystems/input/InputHandler.cpp
        src/subsystems/input/InputHandler.h
        src/subsystems/input/InputState.h
        src/subsystems/input/InputSubsystem.cpp
        src/subsystems/input/InputSubsystem.h
        src/subsystems/input/InputTrigger.h
        src/subsystems/input/ListenersList.h
        src/subsystems/input/commands/FunctionCommand.h
        src/subsystems/input/commands/ICommand.h
        src/subsystems/persistence/PersistenceError.h
        src/subsystems/persistence/PersistenceSubsystem.cpp
        src/subsystems/persistence/PersistenceSubsystem.h

        # Subsystems: animation
        src/subsystems/animation/ITween.h
        src/subsystems/animation/Tween.h
        src/subsystems/animation/TweenHandle.h
        src/subsystems/animation/TweenSlot.h
        src/subsystems/animation/AnimationSubsystem.cpp
        src/subsystems/animation/AnimationSubsystem.h

        # Subsystems: persistence
        src/subsystems/persistence/GameData.h
        src/subsystems/persistence/ISaveStrategy.h
        src/subsystems/persistence/JsonSaveStrategy.cpp
        src/subsystems/persistence/JsonSaveStrategy.h
        src/subsystems/persistence/LevelSerializer.cpp
        src/subsystems/render/RenderSubsystem.cpp
        src/subsystems/render/Culler.cpp
        src/subsystems/render/RenderQueue.cpp
        src/subsystems/render/CameraView.h
        src/subsystems/render/Culler.h
        src/subsystems/render/RenderItem.h
        src/subsystems/render/RenderQueue.h


        # Overige subsystems

        # AI: implementatie
        src/subsystems/ai/AiAgent.cpp
        src/subsystems/ai/AStarPathFinder.cpp
        src/subsystems/ai/AStarPathFinder.h
        src/subsystems/ai/AISubsystem.cpp
        src/subsystems/ai/FollowTarget.cpp
        src/subsystems/ai/NavAgent.cpp
        src/subsystems/ai/NavGraph.cpp

        src/subsystems/animation/AnimationSubsystem.h
        src/subsystems/audio/AudioSubsystem.h
        src/subsystems/debug/DebugPanel.h
        src/subsystems/debug/DebugSubsystem.cpp
        src/subsystems/debug/DebugSubsystem.h
        src/subsystems/debug/FpsCounter.cpp
        src/subsystems/debug/FpsCounter.h
        src/subsystems/debug/IDebugUi.h
        src/subsystems/debug/NullDebugUi.h
        src/subsystems/debug/OverlayCorner.h
        src/subsystems/editor/LevelEditor.h
        src/subsystems/physics/PhysicsSubsystem.h
        src/subsystems/render/RenderSubsystem.h
        src/subsystems/ui/UISubsystem.h

        src/platform/headless/HeadlessInputSource.cpp
        src/platform/headless/HeadlessInputSource.h
        src/platform/headless/HeadlessPlatformFactory.cpp
        src/platform/headless/HeadlessPlatformFactory.h
        src/platform/headless/HeadlessWindow.cpp
        src/platform/headless/HeadlessWindow.h

        # Utils
        src/utils/Interpolator.cpp
        src/utils/Rect.cpp
        src/utils/KeyCode.cpp
        src/utils/MouseButton.cpp
        src/platform/headless/NullRenderer.h
        include/facades/TweenFacade.h
        src/core/facades/TweenFacade.cpp
        src/core/facades/TweenFacadeBinding.h
        src/subsystems/animation/TweenChannel.h

)

target_include_directories(engine
        PUBLIC include
        PRIVATE src
)

target_link_libraries(engine
        PUBLIC
        project_sanitizers
        project_warnings
        PRIVATE
        SDL3::SDL3
        SDL3_mixer::SDL3_mixer
        ZLIB::ZLIB
        $<IF:$<TARGET_EXISTS:SDL3_image::SDL3_image-shared>,SDL3_image::SDL3_image-shared,SDL3_image::SDL3_image-static>
        nlohmann_json::nlohmann_json
)

if (imgui_FOUND)
    message(STATUS "Engine: debug-UI met ImGui")
    target_sources(engine PRIVATE
            src/backends/imgui/ImGuiDebugUi.cpp
            src/backends/imgui/ImGuiDebugUi.h
    )
    target_link_libraries(engine PRIVATE imgui::imgui)
else ()
    message(STATUS "Engine: ImGui niet gevonden, debug-UI is altijd NullDebugUi")
    target_sources(engine PRIVATE src/backends/imgui/ImGuiDebugUiUnavailable.cpp)
endif ()



target_compile_features(engine PUBLIC cxx_std_20)
