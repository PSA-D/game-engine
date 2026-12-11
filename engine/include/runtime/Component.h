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

        // Maakt een onafhankelijke kopie voor newOwner; niet-ondersteunde componenten geven std::logic_error.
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
