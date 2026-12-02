#pragma once

#include "runtime/IKeyListener.h"
#include "runtime/IMouseListener.h"
#include "utils/KeyCode.h"
#include "utils/MouseButton.h"
#include "utils/Vector2.h"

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
    };
} // namespace engine
