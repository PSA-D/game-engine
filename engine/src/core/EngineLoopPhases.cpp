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

#include <iostream>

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
        Scene* scene = sceneManager.getActiveScene();

        if (scene != nullptr && !editor.isEditing())
        {
            physics.update(Time::getDeltaTime(TimeChannel::Physics), *scene);
            scene->updateBehaviours();
            ai.update(Time::getDeltaTime(TimeChannel::AI), *scene);
            animation.update(Time::getDeltaTime(TimeChannel::Animation), *scene);
            audio.update(Time::getDeltaTime(TimeChannel::Audio), *scene);
        }

        editor.update();
        ui.update(Time::getUnscaledDeltaTime());
        debug.update(Time::getUnscaledDeltaTime());

        sceneManager.processPendingDestruction();
        sceneManager.applyRequestedLevelRestart();

        logFrameStats();
    }

    void EngineLoopPhases::render()
    {
        renderSubsystem.beginFrame();

        if (Scene* scene = sceneManager.getActiveScene(); scene != nullptr)
            renderSubsystem.render(*scene);

        debug.render();
        ui.render();
    }

    void EngineLoopPhases::present()
    {
        renderSubsystem.endFrame();
    }

    void EngineLoopPhases::logFrameStats()
    {
        statsElapsed += Time::getUnscaledDeltaTime();
        ++statsFrames;

        if (statsElapsed >= 1.0F)
        {
            std::cout << "[GameLoop] " << statsFrames << " fps, dt=" << (statsElapsed / static_cast<float>(statsFrames))
                      << " s\n";
            statsElapsed = 0.0F;
            statsFrames = 0;
        }
    }
} // namespace engine
