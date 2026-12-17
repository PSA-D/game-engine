#include "facades/TweenFacade.h"

#include "core/facades/TweenFacadeBinding.h"
#include "subsystems/animation/AnimationSubsystem.h"
#include "subsystems/animation/Tween.h"
#include "subsystems/animation/TweenChannel.h"

#include <memory>
#include <stdexcept>

namespace engine
{
    namespace
    {
        subsystems::AnimationSubsystem* boundAnimation = nullptr; // only visible in this file

        auto animation() -> subsystems::AnimationSubsystem&
        {
            if (boundAnimation == nullptr)
            {
                throw std::logic_error("TweenFacade used while there is no engine");
            }
            return *boundAnimation;
        }

        auto toId(subsystems::TweenHandle handle) -> TweenId
        {
            return (static_cast<TweenId>(handle.generation) << 32) | handle.id;
        }

        auto toHandle(TweenId id) -> subsystems::TweenHandle
        {
            return {.id = static_cast<std::uint32_t>(id & 0xFFFFFFFFU),
                    .generation = static_cast<std::uint32_t>(id >> 32)};
        }
    } // namespace

    void bindTweenFacade(subsystems::AnimationSubsystem& animationSubsystem) noexcept
    {
        boundAnimation = &animationSubsystem;
    }

    void unbindTweenFacade() noexcept
    {
        boundAnimation = nullptr;
    }

    auto TweenFacade::moveTo(GameObject& target,
                             const Vector2& endPosition,
                             float duration,
                             Easing easing,
                             std::function<void()> onComplete) -> TweenId
    {
        auto tween = std::make_unique<subsystems::Tween<Vector2>>(
            target.getTransform().getLocalPosition(),
            endPosition,
            &target,
            duration,
            easing,
            [&target](const Vector2& position) { target.getTransform().setLocalPosition(position); },
            [onComplete = std::move(onComplete)](const Vector2&)
            {
                if (onComplete)
                    onComplete();
            },
            subsystems::TweenChannel::Position);

        return toId(animation().addTween(std::move(tween)));
    }

    auto TweenFacade::rotateTo(GameObject& target,
                               float endRotation,
                               float duration,
                               Easing easing,
                               std::function<void()> onComplete) -> TweenId
    {
        auto tween = std::make_unique<subsystems::Tween<float>>(
            target.getTransform().getLocalRotation(),
            endRotation,
            &target,
            duration,
            easing,
            [&target](const float& rotation) { target.getTransform().setLocalRotation(rotation); },
            [onComplete = std::move(onComplete)](const float&)
            {
                if (onComplete)
                    onComplete();
            },
            subsystems::TweenChannel::Rotation);

        return toId(animation().addTween(std::move(tween)));
    }

    auto TweenFacade::scaleTo(GameObject& target,
                              const Vector2& endScale,
                              float duration,
                              Easing easing,
                              std::function<void()> onComplete) -> TweenId
    {
        auto tween = std::make_unique<subsystems::Tween<Vector2>>(
            target.getTransform().getLocalScale(),
            endScale,
            &target,
            duration,
            easing,
            [&target](const Vector2& scale) { target.getTransform().setLocalScale(scale); },
            [onComplete = std::move(onComplete)](const Vector2&)
            {
                if (onComplete)
                    onComplete();
            },
            subsystems::TweenChannel::Scale);

        return toId(animation().addTween(std::move(tween)));
    }

    auto TweenFacade::createProgressTween(GameObject& target,
                                          float duration,
                                          Easing easing,
                                          std::function<void(float)> onProgress,
                                          std::function<void()> onComplete) -> TweenId
    {
        // 0 -> 1 with the easing applied by the tween; the lambda in to<T> maps it to T.
        auto tween = std::make_unique<subsystems::Tween<float>>(
            0.0F,
            1.0F,
            &target,
            duration,
            easing,
            [fn = std::move(onProgress)](const float& progress) { fn(progress); },
            [onComplete = std::move(onComplete)](const float&)
            {
                if (onComplete)
                    onComplete();
            },
            subsystems::TweenChannel::None);

        return toId(animation().addTween(std::move(tween)));
    }

    bool TweenFacade::isAlive(TweenId id)
    {
        return id != 0 && animation().tweenIsActive(toHandle(id));
    }

    void TweenFacade::cancel(TweenId id)
    {
        if (id != 0)
            animation().removeTween(toHandle(id));
    }

    void TweenFacade::cancelAll(const GameObject& target)
    {
        animation().removeTweensOf(target);
    }
} // namespace engine
