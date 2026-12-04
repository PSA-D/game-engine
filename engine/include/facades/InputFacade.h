#pragma once

#include "runtime/IKeyListener.h"
#include "runtime/IMouseListener.h"
#include "utils/KeyCode.h"
#include "utils/MouseButton.h"
#include "utils/Vector2.h"

#include <string>
#include <vector>

namespace engine
{
    // De facade voor de input.
    // De gamedeveloper gebruikt alleen deze facade voor input handelingen.
    class InputFacade
    {
    public:
        InputFacade() = delete;
        ~InputFacade() = default;
        InputFacade(const InputFacade&) = delete;
        InputFacade& operator=(const InputFacade&) = delete;
        InputFacade(InputFacade&&) = delete;
        InputFacade& operator=(InputFacade&&) = delete;

        static bool getKey(KeyCode key);     // Checkt of de key wordt ingedrukt
        static bool getKeyDown(KeyCode key); // enz.
        static bool getKeyUp(KeyCode key);
        static bool getMouseButton(MouseButton button);
        static bool getMouseButtonDown(MouseButton button);
        static bool getMouseButtonUp(MouseButton button);

        static Vector2 getMousePosition();
        static Vector2 getMouseDelta();
        static Vector2 getMouseWheel();

        static void addKeyListener(IKeyListener* listener);
        static void removeKeyListener(IKeyListener* listener);
        static void addMouseListener(IMouseListener* listener);
        static void removeMouseListener(IMouseListener* listener);

        // Action mapping
        static bool bindAction(const std::string& action, KeyCode key);
        static bool bindAction(const std::string& action, MouseButton button);
        static bool unbindAction(const std::string& action, KeyCode key);
        static bool unbindAction(const std::string& action, MouseButton button);
        static bool clearBindings(const std::string& action);

        static bool getAction(const std::string& action);
        static bool getActionDown(const std::string& action);
        static bool getActionUp(const std::string& action);
    };
} // namespace engine
