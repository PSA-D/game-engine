#pragma once

#include "runtime/GameObject.h"
#include "subsystems/animation/ITween.h"
#include "utils/Easing.h"
#include "utils/Interpolator.h"

#include <algorithm>
#include <functional>
#include <utility>

namespace engine::subsystems
{
    template <typename T>
    class Tween final : public ITween
    {
    public:
        Tween(T startValue,
              T endValue,
              engine::GameObject* target,
              float duration,
              Easing easing,
              std::function<void(const T&)> onUpdate,
              std::function<void(const T&)> onComplete = {});

        void update(float deltaTime) override;

        [[nodiscard]] bool isFinished() const override;
        [[nodiscard]] const engine::GameObject* getTarget() const override;

    private:
        T startValue;
        T endValue;

        const engine::GameObject* target;

        float duration;
        float elapsedTime{0.0F};

        Easing easing;

        std::function<void(const T&)> onUpdate;
        std::function<void(const T&)> onComplete;
        bool finished{false};
    };
} // namespace engine::subsystems

namespace engine::subsystems
{
    template <typename T>
    Tween<T>::Tween(T startValue,
                    T endValue,
                    engine::GameObject* target,
                    float duration,
                    Easing easing,
                    std::function<void(const T&)> onUpdate,
                    std::function<void(const T&)> onComplete)
        : startValue(std::move(startValue))
        , endValue(std::move(endValue))
        , target(target)
        , duration(duration)
        , easing(easing)
        , onUpdate(std::move(onUpdate))
        , onComplete(std::move(onComplete))
    {
    }

    template <typename T>
    void Tween<T>::update(float deltaTime)
    {
        if (finished)
        {
            return;
        }

        elapsedTime += deltaTime;

        const float progress = duration <= 0.0F ? 1.0F : std::clamp(elapsedTime / duration, 0.0F, 1.0F);
        const float eased = Interpolator::ease(easing, progress);
        const T value = Interpolator::lerp(startValue, endValue, eased);

        if (onUpdate)
        {
            onUpdate(value);
        }

        if (progress >= 1.0F)
        {
            if (onUpdate)
            {
                onUpdate(endValue);
            }
            finished = true;
            if (onComplete)
            {
                onComplete();
            }
        }
    }

    template <typename T>
    bool Tween<T>::isFinished() const
    {
        return finished;
    }

    template <typename T>
    const engine::GameObject* Tween<T>::getTarget() const
    {
        return target;
    }
} // namespace engine::subsystems
