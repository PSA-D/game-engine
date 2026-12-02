#pragma once

#include "assets/AssetManager.h"
#include "runtime/GameObject.h"
#include "runtime/Scene.h"
#include "subsystems/animation/ITween.h"
#include "subsystems/animation/TweenHandle.h"
#include "subsystems/animation/TweenSlot.h"

#include <memory>
#include <vector>

namespace engine::subsystems
{
    class AnimationSubsystem
    {
    public:
        explicit AnimationSubsystem(assets::AssetManager& assetManager);

        void update(float deltaTime, Scene& scene);

        [[nodiscard]]
        TweenHandle addTween(std::unique_ptr<ITween> tween);

        void removeTween(TweenHandle handle);

        void removeTweensOf(const engine::GameObject& target);

    private:
        void updateAnimators(Scene& scene, float deltaTime);
        void updateTweens(float deltaTime);

        [[nodiscard]]
        TweenSlot* resolve(TweenHandle handle);

        assets::AssetManager& assets;

        std::vector<TweenSlot> tweens;
    };
} // namespace engine::subsystems
