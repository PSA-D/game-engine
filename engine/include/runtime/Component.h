#pragma once

#include <memory>

namespace engine
{
    class GameObject;

    class Component
    {
    public:
        explicit Component(GameObject& owner) noexcept;
        virtual ~Component();

        // Return a fresh component of the same type attached to newOwner; unsupported components throw.
        [[nodiscard]] virtual std::unique_ptr<Component> clone(GameObject& newOwner) const;

        [[nodiscard]] GameObject& getOwner() noexcept;
        [[nodiscard]] const GameObject& getOwner() const noexcept;

        [[nodiscard]] bool isEnabled() const noexcept;
        void setEnabled(bool enabled) noexcept;

    private:
        GameObject& owner;
        bool enabled{true};
    };
} // namespace engine
