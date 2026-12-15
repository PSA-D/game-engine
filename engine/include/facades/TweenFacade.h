#pragma once

#include "runtime/GameObject.h"
#include "utils/Easing.h"
#include "utils/Interpolator.h"
#include "utils/Vector2.h"

#include <cstdint>
#include <functional>
#include <utility>

namespace engine
{
    using TweenId = std::uint64_t; // 0 is invalide

    class TweenFacade
    {
    public:
        TweenFacade() = delete;
        ~TweenFacade() = default;
        TweenFacade(const TweenFacade&) = delete;
        TweenFacade& operator=(const TweenFacade&) = delete;
        TweenFacade(TweenFacade&&) = delete;
        TweenFacade& operator=(TweenFacade&&) = delete;

        // Vervangt elke bezige move tween op dit object
        static TweenId moveTo(GameObject& target,
                              const Vector2& endPosition,
                              float duration,
                              Easing easing = Easing::Linear,
                              std::function<void()> onComplete = nullptr);

        // Vervangt elke bezige move tween op dit object
        static TweenId rotateTo(GameObject& target,
                                float endRotation,
                                float duration,
                                Easing easing = Easing::Linear,
                                std::function<void()> onComplete = nullptr);

        // Vervangt elke bezige move tween op dit object
        static TweenId scaleTo(GameObject& target,
                               const Vector2& endScale,
                               float duration,
                               Easing easing = Easing::Linear,
                               std::function<void()> onComplete = nullptr);

        // Generieke tween. Vervangt GEEN andere tweens: overlappende tweens op dezelfde
        // eigendom zijn de verantwoordelijkheid van de caller (gebruik cancel())
        template <typename T>
        static TweenId to(GameObject& target,
                          T startValue,
                          T endValue,
                          float duration,
                          std::function<void(const T&)> onUpdate,
                          Easing easing = Easing::Linear,
                          std::function<void()> onComplete = nullptr)
        {
            return createProgressTween(
                target,
                duration,
                easing,
                [start = std::move(startValue), end = std::move(endValue), func = std::move(onUpdate)](float eased)
                {
                    if (func)
                        func(Interpolator::lerp(start, end, eased));
                },
                std::move(onComplete));
        }

        [[nodiscard]] static bool isAlive(TweenId id);
        static void cancel(TweenId id);
        static void cancelAll(const GameObject& target);

    private:
        static auto createProgressTween(GameObject& target,
                                        float duration,
                                        Easing easing,
                                        std::function<void(float)> onProgress,
                                        std::function<void()> onComplete) -> TweenId;
    };
} // namespace engine
