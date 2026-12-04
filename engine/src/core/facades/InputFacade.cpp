#include "facades/InputFacade.h"

#include "core/facades/InputFacadeBinding.h"
#include "subsystems/input/InputSubsystem.h"

#include <stdexcept>

namespace engine
{
    namespace
    {
        subsystems::InputSubsystem* boundInput = nullptr; // alleen zichtbaar in dit bestand

        subsystems::InputSubsystem& input()
        {
            if (boundInput == nullptr)
                throw std::logic_error("InputFacade gebruikt terwijl er geen engine is");
            return *boundInput;
        }
    } // namespace

    void bindInputFacade(subsystems::InputSubsystem& input) noexcept
    {
        boundInput = &input;
    }
    void unbindInputFacade() noexcept
    {
        boundInput = nullptr;
    }

    bool InputFacade::getKey(KeyCode key)
    {
        return input().getKey(key);
    }
    bool InputFacade::getKeyDown(KeyCode key)
    {
        return input().getKeyDown(key);
    }
    bool InputFacade::getKeyUp(KeyCode key)
    {
        return input().getKeyUp(key);
    }

    bool InputFacade::getMouseButton(MouseButton button)
    {
        return input().getMouseButton(button);
    }
    bool InputFacade::getMouseButtonDown(MouseButton button)
    {
        return input().getMouseButtonDown(button);
    }
    bool InputFacade::getMouseButtonUp(MouseButton button)
    {
        return input().getMouseButtonUp(button);
    }

    Vector2 InputFacade::getMousePosition()
    {
        return input().getMousePosition();
    }
    Vector2 InputFacade::getMouseDelta()
    {
        return input().getMouseDelta();
    }
    Vector2 InputFacade::getMouseWheel()
    {
        return input().getMouseWheel();
    }

    void InputFacade::addKeyListener(IKeyListener* listener)
    {
        input().addKeyListener(listener);
    }
    void InputFacade::removeKeyListener(IKeyListener* listener)
    {
        if (boundInput == nullptr) // Extra veiligheid voor netjes afhandelen
            return;
        input().removeKeyListener(listener);
    }
    void InputFacade::addMouseListener(IMouseListener* listener)
    {
        input().addMouseListener(listener);
    }
    void InputFacade::removeMouseListener(IMouseListener* listener)
    {
        if (boundInput == nullptr) // Extra veiligheid voor netjes afhandelen
            return;
        input().removeMouseListener(listener);
    }

    bool InputFacade::bindAction(const std::string& action, KeyCode key)
    {
        return input().bindAction(action, key);
    }
    bool InputFacade::bindAction(const std::string& action, MouseButton button)
    {
        return input().bindAction(action, button);
    }
    bool InputFacade::unbindAction(const std::string& action, KeyCode key)
    {
        return input().unbindAction(action, key);
    }
    bool InputFacade::unbindAction(const std::string& action, MouseButton button)
    {
        return input().unbindAction(action, button);
    }
    bool InputFacade::clearBindings(const std::string& action)
    {
        return input().clearBindings(action);
    }

    bool InputFacade::getAction(const std::string& action)
    {
        return input().getAction(action);
    }
    bool InputFacade::getActionDown(const std::string& action)
    {
        return input().getActionDown(action);
    }
    bool InputFacade::getActionUp(const std::string& action)
    {
        return input().getActionUp(action);
    }
} // namespace engine
