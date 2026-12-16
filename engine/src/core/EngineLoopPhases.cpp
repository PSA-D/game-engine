#include "core/EngineLoopPhases.h"

#include "facades/Time.h"
#include "runtime/Scene.h"
#include "runtime/SceneManager.h"
#include "subsystems/ai/AISubsystem.h"
#include "subsystems/animation/AnimationSubsystem.h"
#include "subsystems/audio/AudioSubsystem.h"
#include "subsystems/debug/DebugSubsystem.h"
#include "subsystems/editor/LevelEditor.h"
#include "subsystems/input/InputSubsystem.h"
#include "subsystems/physics/PhysicsSubsystem.h"
#include "subsystems/render/RenderSubsystem.h"
#include "subsystems/ui/UISubsystem.h"

namespace engine
{
    EngineLoopPhases::EngineLoopPhases(SceneManager& sceneManager,
                                       subsystems::InputSubsystem& input,
                                       subsystems::PhysicsSubsystem& physics,
                                       subsystems::AnimationSubsystem& animation,
                                       subsystems::AudioSubsystem& audio,
                                       subsystems::RenderSubsystem& render,
                                       subsystems::AISubsystem& ai,
                                       subsystems::UISubsystem& ui,
                                       subsystems::DebugSubsystem& debug,
                                       subsystems::LevelEditor& editor)
        : sceneManager(sceneManager)
        , inputSubsystem(input)
        , physics(physics)
        , animation(animation)
        , audio(audio)
        , renderSubsystem(render)
        , ai(ai)
        , ui(ui)
        , debug(debug)
        , editor(editor)
    {
    }

    void EngineLoopPhases::input()
    {
        inputSubsystem.update();
    }

    bool EngineLoopPhases::isQuitRequested() const
    {
        return inputSubsystem.isQuitRequested();
    }

    void EngineLoopPhases::gameplay()
    {
        if (!editor.isEditing())
        {
            auto& activeScenes = sceneManager.getActiveScenes();

            physics.update(Time::getDeltaTime(TimeChannel::Physics), activeScenes);

            for (Scene* scene : sceneManager.getActiveScenes())
                scene->updateBehaviours();

            ai.update(Time::getDeltaTime(TimeChannel::AI), activeScenes);
            animation.update(Time::getDeltaTime(TimeChannel::Animation), activeScenes);
            audio.update(Time::getDeltaTime(TimeChannel::Audio), activeScenes);
        }

        editor.update();
        ui.update(Time::getUnscaledDeltaTime());
        debug.update(Time::getUnscaledDeltaTime());

        sceneManager.processPendingDestruction();
        sceneManager.applyRequestedLevelRestart();
    }

    void EngineLoopPhases::render()
    {
        renderSubsystem.beginFrame();

        for (Scene* scene : sceneManager.getActiveScenes())
            renderSubsystem.render(*scene);

        debug.render();
        ui.render();
    }

    void EngineLoopPhases::present()
    {
        renderSubsystem.endFrame();
    }
} // namespace engine
