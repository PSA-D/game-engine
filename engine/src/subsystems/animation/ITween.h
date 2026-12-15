#pragma once

#include "TweenChannel.h"

namespace engine
{
    class GameObject;
} // namespace engine


namespace engine::subsystems
{
    class ITween
    {
    public:
        ITween() = default;
        virtual ~ITween() = default;

        ITween(const ITween&) = delete;
        auto operator=(const ITween&) -> ITween& = delete;
        ITween(ITween&&) = delete;
        auto operator=(ITween&&) -> ITween& = delete;

        virtual void update(float deltaTime) = 0;

        [[nodiscard]] virtual bool isFinished() const = 0;
        [[nodiscard]] virtual const GameObject* getTarget() const = 0;
        [[nodiscard]] virtual TweenChannel getChannel() const noexcept = 0;
    };
} // namespace engine::subsystems
