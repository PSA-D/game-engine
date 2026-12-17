#pragma once

#include "runtime/GameObject.h"
#include "runtime/Scene.h"
#include "runtime/Transform.h"
#include "subsystems/animation/ITween.h"
#include "subsystems/animation/Tween.h"
#include "subsystems/animation/TweenHandle.h"
#include "subsystems/animation/TweenSlot.h"
#include "subsystems/assets/AssetManager.h"
#include "utils/Easing.h"
#include "utils/Vector2.h"

#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace engine::subsystems
{
    class AnimationSubsystem
    {
    public:
        explicit AnimationSubsystem(assets::AssetManager& assetManager);

        void update(float deltaTime, const std::vector<Scene*>& scenes);

        [[nodiscard]]
        TweenHandle addTween(std::unique_ptr<ITween> tween);

        void removeTween(TweenHandle handle);
        void removeTweensOf(const GameObject& target);

        // AnimationSubsystem.h
        [[nodiscard]] bool tweenIsActive(TweenHandle handle) const;

    private:
        void updateAnimators(const Scene& scene, float deltaTime) const;
        void updateTweens(float deltaTime);

        void removeTweensOf(const GameObject& target, TweenChannel channel);
        void applyFrame(GameObject& gameObject, const assets::AnimationClip& clip, float elapsed) const;

        [[nodiscard]]
        TweenSlot* resolve(TweenHandle handle);

        assets::AssetManager& assets;

        std::vector<TweenSlot> tweens;
    };

    // -- Tween methods --

    inline TweenHandle tweenLocalPosition(AnimationSubsystem& animations,
                                          engine::GameObject& target,
                                          const Vector2& startPosition,
                                          const Vector2& endPosition,
                                          float duration,
                                          Easing easing = Easing::Linear,
                                          std::function<void()> onComplete = {})
    {
        auto tween = std::make_unique<Tween<Vector2>>(
            startPosition,
            endPosition,
            &target,
            duration,
            easing,
            [&target](const Vector2& pos) { target.getTransform().setLocalPosition(pos); },
            [onComplete = std::move(onComplete)](const Vector2&)
            {
                if (onComplete)
                    onComplete();
            });

        return animations.addTween(std::move(tween));
    }

    inline TweenHandle tweenLocalPositionTo(AnimationSubsystem& animations,
                                            engine::GameObject& target,
                                            const Vector2& endPosition,
                                            float duration,
                                            Easing easing = Easing::Linear,
                                            std::function<void()> onComplete = {})
    {
        const Vector2 startPosition = target.getTransform().getLocalPosition();
        return tweenLocalPosition(
            animations, target, startPosition, endPosition, duration, easing, std::move(onComplete));
    }

    inline TweenHandle tweenLocalRotation(AnimationSubsystem& animations,
                                          engine::GameObject& target,
                                          float startRotationRadians,
                                          float endRotationRadians,
                                          float duration,
                                          Easing easing = Easing::Linear,
                                          std::function<void()> onComplete = {})
    {
        auto tween = std::make_unique<Tween<float>>(
            startRotationRadians,
            endRotationRadians,
            &target,
            duration,
            easing,
            [&target](const float& rot) { target.getTransform().setLocalRotation(rot); },
            [onComplete = std::move(onComplete)](const float&)
            {
                if (onComplete)
                    onComplete();
            });

        return animations.addTween(std::move(tween));
    }

    inline TweenHandle tweenLocalRotationTo(AnimationSubsystem& animations,
                                            engine::GameObject& target,
                                            float endRotationRadians,
                                            float duration,
                                            Easing easing = Easing::Linear,
                                            std::function<void()> onComplete = {})
    {
        const float startRotation = target.getTransform().getLocalRotation();
        return tweenLocalRotation(
            animations, target, startRotation, endRotationRadians, duration, easing, std::move(onComplete));
    }

    inline TweenHandle tweenLocalScale(AnimationSubsystem& animations,
                                       engine::GameObject& target,
                                       const Vector2& startScale,
                                       const Vector2& endScale,
                                       float duration,
                                       Easing easing = Easing::Linear,
                                       std::function<void()> onComplete = {})
    {
        auto tween = std::make_unique<Tween<Vector2>>(
            startScale,
            endScale,
            &target,
            duration,
            easing,
            [&target](const Vector2& scale) { target.getTransform().setLocalScale(scale); },
            [onComplete = std::move(onComplete)](const Vector2&)
            {
                if (onComplete)
                    onComplete();
            });

        return animations.addTween(std::move(tween));
    }

    inline TweenHandle tweenLocalScaleTo(AnimationSubsystem& animations,
                                         engine::GameObject& target,
                                         const Vector2& endScale,
                                         float duration,
                                         Easing easing = Easing::Linear,
                                         std::function<void()> onComplete = {})
    {
        const Vector2 startScale = target.getTransform().getLocalScale();
        return tweenLocalScale(animations, target, startScale, endScale, duration, easing, std::move(onComplete));
    }
} // namespace engine::subsystems
