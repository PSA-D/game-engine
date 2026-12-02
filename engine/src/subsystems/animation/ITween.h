#pragma once

namespace engine::subsystems
{
    class GameObject;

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

    };
}
