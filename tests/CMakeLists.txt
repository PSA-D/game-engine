cmake_minimum_required(VERSION 3.25)

find_package(Catch2 3 CONFIG REQUIRED)
find_package(SDL3 CONFIG REQUIRED) # BackendTests gebruiken SDL rechtstreeks
find_package(SDL3_image CONFIG REQUIRED)

# Tests mogen de interne headers van de engine gebruiken (engine/src).
set(ENGINE_INTERNAL_INCLUDE_DIR ${PROJECT_SOURCE_DIR}/engine/src)

add_executable(EngineTests
        test_engine.cpp
        core/CompositionRootTest.cpp
        core/EngineLoopPhasesTest.cpp
        core/FakeClock.h
        core/FrameLimiterTest.cpp
        core/FrameTimerTest.cpp
        core/GameLoopTest.cpp
        core/SpyLoopPhases.h
        core/TimeTest.cpp
        core/TimeTestAccess.h
        platform/HeadlessPlatformTest.cpp
        platform/VoiceHandleTest.cpp
        test_game_object.cpp
        render/RenderQueueTest.cpp
        render/RenderSubsystemTest.cpp
        persistence/JsonSaveStrategyIntegrationTest.cpp
        persistence/JsonSaveStrategyTest.cpp
        persistence/PersistenceTestData.h
        persistence/PersistenceSubsystemTest.cpp
        persistence/PersistenceFacadeTest.cpp
        persistence/PersistenceFacadeIntegrationTest.cpp
        subsystems/animation/TweenHandleTest.cpp
        subsystems/animation/TweenTest.cpp
        subsystems/animation/AnimationSubsystemTest.cpp
)

target_link_libraries(EngineTests PRIVATE
        engine
        project_sanitizers
        project_warnings
        Catch2::Catch2WithMain
)

target_include_directories(EngineTests PRIVATE ${ENGINE_INTERNAL_INCLUDE_DIR})

add_test(NAME EngineTests COMMAND EngineTests)

add_executable(UtilsTests
        utils/AssetHandleTest.cpp
        utils/ColorTest.cpp
        utils/InterpolatorTest.cpp
        utils/MatrixTest.cpp
        utils/RectTest.cpp
        utils/Vector2Test.cpp
)

target_link_libraries(UtilsTests PRIVATE
        engine
        project_sanitizers
        project_warnings
        Catch2::Catch2WithMain
)

add_test(NAME UtilsTests COMMAND UtilsTests)

add_executable(BackendTests
        backends/sdl3/SDL3InputSourceTest.cpp
        backends/sdl3/SDL3KeyMapTest.cpp
        backends/sdl3/SDL3AudioClipTest.cpp
)

target_link_libraries(BackendTests PRIVATE
        engine
        project_sanitizers
        project_warnings
        Catch2::Catch2WithMain
        SDL3::SDL3
)

target_include_directories(BackendTests PRIVATE ${ENGINE_INTERNAL_INCLUDE_DIR})

add_test(NAME BackendTests COMMAND BackendTests)

add_executable(RuntimeTests
        runtime/DataNodeTest.cpp
        runtime/InputListenersTest.cpp
        runtime/LevelTest.cpp
        runtime/RegionTest.cpp
        runtime/SceneTest.cpp
        runtime/BehaviourScriptTest.cpp
        runtime/EventBusTest.cpp
        runtime/AudioSourceTest.cpp
        runtime/AnimatorTest.cpp
        runtime/PlatformerMovementTest.cpp
        runtime/DemoEnemiesTest.cpp
        runtime/DemoAIOverlayTest.cpp

)

target_link_libraries(RuntimeTests PRIVATE
        engine
        project_sanitizers
        project_warnings
        Catch2::Catch2WithMain
)

target_include_directories(RuntimeTests PRIVATE ${ENGINE_INTERNAL_INCLUDE_DIR})

target_include_directories(RuntimeTests PRIVATE ${PROJECT_SOURCE_DIR}/game/src ${ENGINE_INTERNAL_INCLUDE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})

add_test(NAME RuntimeTests COMMAND RuntimeTests)

add_executable(DebugTests
        debug/DebugSubsystemTest.cpp
        debug/FpsCounterTest.cpp
        debug/SpyDebugUi.h
        support/FakeInputSource.h
)

target_link_libraries(DebugTests PRIVATE
        engine
        project_sanitizers
        project_warnings
        Catch2::Catch2WithMain
)

target_include_directories(DebugTests PRIVATE ${ENGINE_INTERNAL_INCLUDE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})

add_test(NAME DebugTests COMMAND DebugTests)

# Alleen als de engine met ImGui is gebouwd (lokaal; in CI staat ImGui uit).
# Draait met SDL's "offscreen"-videodriver en de software-renderer, dus zonder echt venster.
find_package(imgui CONFIG QUIET)
if (imgui_FOUND)
    add_executable(ImGuiBackendTests
            backends/imgui/ImGuiDebugUiTest.cpp
            support/FakeInputSource.h
    )

    target_link_libraries(ImGuiBackendTests PRIVATE
            engine
            project_sanitizers
            project_warnings
            Catch2::Catch2WithMain
            SDL3::SDL3
    )

    target_include_directories(ImGuiBackendTests PRIVATE ${ENGINE_INTERNAL_INCLUDE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})

    add_test(NAME ImGuiBackendTests COMMAND ImGuiBackendTests)
endif ()

add_executable(SubsystemTests
        input/InputHandlerTests.cpp
        persistence/JsonSaveStrategyIntegrationTest.cpp
        persistence/JsonSaveStrategyTest.cpp
        persistence/PersistenceTestData.h
        persistence/PersistenceSubsystemTest.cpp
        subsystems/Audio/MusicInstanceTests.cpp
        subsystems/Audio/ActiveSfxTests.cpp
        subsystems/Audio/AudioSubsystemTest.cpp
        persistence/PersistenceFacadeTest.cpp
        persistence/PersistenceFacadeIntegrationTest.cpp
        input/ActionMapperTests.cpp
        subsystems/animation/TweenHandleTest.cpp
        subsystems/animation/TweenTest.cpp
        subsystems/animation/AnimationSubsystemTest.cpp
        subsystems/animation/TweenFacadeTest.cpp

)

target_link_libraries(SubsystemTests PRIVATE
        engine
        project_sanitizers
        project_warnings
        Catch2::Catch2WithMain
)

target_include_directories(SubsystemTests PRIVATE ${ENGINE_INTERNAL_INCLUDE_DIR})

add_test(NAME SubsystemTests COMMAND SubsystemTests)

add_executable(PathfindingTests
        ai/AISubsystemTest.cpp
        ai/NavAgentTest.cpp
        ai/NavGraphTest.cpp
        ai/PathfindingTest.cpp
)

target_link_libraries(PathfindingTests PRIVATE
        engine
        project_sanitizers
        project_warnings
        Catch2::Catch2WithMain
)

target_include_directories(PathfindingTests PRIVATE ${ENGINE_INTERNAL_INCLUDE_DIR})

add_test(NAME PathfindingTests COMMAND PathfindingTests)

add_executable(IntegrationTests
        integration/core/GameLoopQuitTest.cpp
        integration/core/ScriptedInputSource.h
        integration/input/InputSubsystemTests.cpp
        integration/input/InputFacadeTests.cpp
        integration/input/SDL3InputTests.cpp
        persistence/PersistenceSubsystemIntegrationTest.cpp
        integration/audio/AudioFacadeTest.cpp
        persistence/PersistenceFacadeTest.cpp
        persistence/PersistenceFacadeIntegrationTest.cpp
        integration/animation/TweenIntegrationTest.cpp
)

target_link_libraries(IntegrationTests PRIVATE
        engine
        project_sanitizers
        project_warnings
        Catch2::Catch2WithMain
)

target_include_directories(IntegrationTests PRIVATE ${ENGINE_INTERNAL_INCLUDE_DIR})

add_test(NAME IntegrationTests COMMAND IntegrationTests)

add_executable(AssetTests
        assets/AssetCacheTest.cpp
        assets/AssetManagerTest.cpp
        assets/AnimationClipTest.cpp
)

target_link_libraries(AssetTests PRIVATE
        engine
        project_sanitizers
        project_warnings
        Catch2::Catch2WithMain
        SDL3::SDL3
        $<IF:$<TARGET_EXISTS:SDL3_image::SDL3_image-shared>,SDL3_image::SDL3_image-shared,SDL3_image::SDL3_image-static>
)

target_include_directories(AssetTests PRIVATE ${ENGINE_INTERNAL_INCLUDE_DIR})

add_test(NAME AssetTests COMMAND AssetTests)
