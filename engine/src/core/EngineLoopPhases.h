#pragma once

#include "IGameLoopPhases.h"

namespace engine
{
    class SceneManager;
} // namespace engine

namespace engine::subsystems
{
    class InputSubsystem;
    class PhysicsSubsystem;
    class AnimationSubsystem;
    class AudioSubsystem;
    class RenderSubsystem;
    class AISubsystem;
    class UISubsystem;
    class DebugSubsystem;
    class LevelEditor;
} // namespace engine::subsystems

namespace engine
{
    // De echte invulling van de vier fasen: koppelt de GameLoop aan de subsystemen.
    // Elk subsysteem krijgt de deltaTime van zijn eigen tijdkanaal (zie Time / TimeChannel).
    //
    //   input     input.update()
    //   gameplay  physics → scripts → ai → animation → audio → editor → ui → debug
    //             opruimen: vernietigde objecten weg, level-restart
    //   render    beginFrame → scene → debug → ui
    //   present   endFrame
    class EngineLoopPhases final : public IGameLoopPhases
    {
    public:
        EngineLoopPhases(SceneManager& sceneManager,
                         subsystems::InputSubsystem& input,
                         subsystems::PhysicsSubsystem& physics,
                         subsystems::AnimationSubsystem& animation,
                         subsystems::AudioSubsystem& audio,
                         subsystems::RenderSubsystem& render,
                         subsystems::AISubsystem& ai,
                         subsystems::UISubsystem& ui,
                         subsystems::DebugSubsystem& debug,
                         subsystems::LevelEditor& editor);

        void input() override;
        [[nodiscard]] bool isQuitRequested() const override;
        void gameplay() override;
        void render() override;
        void present() override;

    private:
        void logFrameStats(); // TIJDELIJK, tot het DebugSubsystem (FpsCounter) er is

        // eigenaar is EngineImpl.
        SceneManager& sceneManager;
        subsystems::InputSubsystem& inputSubsystem;
        subsystems::PhysicsSubsystem& physics;
        subsystems::AnimationSubsystem& animation;
        subsystems::AudioSubsystem& audio;
        subsystems::RenderSubsystem& renderSubsystem;
        subsystems::AISubsystem& ai;
        subsystems::UISubsystem& ui;
        subsystems::DebugSubsystem& debug;
        subsystems::LevelEditor& editor;

        float statsElapsed{0.0F};
        int statsFrames{0};
    };
} // namespace engine
