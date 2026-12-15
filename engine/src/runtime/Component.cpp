#include "runtime/Component.h"

#include <stdexcept>
#include <string>
#include <typeinfo>

namespace engine
{
    Component::Component(GameObject& ownerObject) noexcept
        : owner(ownerObject)
    {
    }

    Component::~Component() = default;

    std::unique_ptr<Component> Component::clone(GameObject& newOwner) const
    {
        static_cast<void>(newOwner);
        throw std::logic_error(std::string{"Component does not support cloning: "} + typeid(*this).name());
    }

    GameObject& Component::getOwner() noexcept
    {
        return owner;
    }

    const GameObject& Component::getOwner() const noexcept
    {
        return owner;
    }

    bool Component::isEnabled() const noexcept
    {
        return enabled;
    }

    void Component::setEnabled(bool newEnabled) noexcept
    {
        enabled = newEnabled;
    }
} // namespace engine
