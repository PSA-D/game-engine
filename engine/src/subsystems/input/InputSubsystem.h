#pragma once

#include "ActionMapper.h"
#include "InputHandler.h"
#include "InputState.h"
#include "ListenersList.h"
#include "platform/IInputSource.h"
#include "runtime/IKeyListener.h"
#include "runtime/IMouseListener.h"

#include <vector>

namespace engine::subsystems
{
    class InputSubsystem
    {
    public:
        explicit InputSubsystem(platform::IInputSource& source)
            : source_(source)
        {
        }

        void update();
        void processEvent(const platform::PlatformEvent& event);

        void addKeyListener(IKeyListener* listener);
        void removeKeyListener(IKeyListener* listener);
        void addMouseListener(IMouseListener* listener);
        void removeMouseListener(IMouseListener* listener);

        bool getKey(KeyCode key) const;     // Checkt of de key wordt ingedrukt
        bool getKeyDown(KeyCode key) const; // enz.
        bool getKeyUp(KeyCode key) const;
        bool getMouseButton(MouseButton button) const;
        bool getMouseButtonDown(MouseButton button) const;
        bool getMouseButtonUp(MouseButton button) const;

        Vector2 getMousePosition() const;
        Vector2 getMouseDelta() const;
        Vector2 getMouseWheel() const;

        bool bindAction(const std::string& action, KeyCode key);
        bool bindAction(const std::string& action, MouseButton button);
        bool unbindAction(const std::string& action, KeyCode key);
        bool unbindAction(const std::string& action, MouseButton button);
        bool clearBindings(const std::string& action);

        bool getAction(const std::string& action) const;
        bool getActionDown(const std::string& action) const;
        bool getActionUp(const std::string& action) const;
        void onAction(const std::string& action, InputTrigger trigger, std::unique_ptr<ICommand> command);

        InputHandler& getHandler();
        bool isQuitRequested() const;
        std::vector<platform::WindowEvent> takeWindowEvents(); // Neemt alle events en leegt de lijst

    private:
        void beginFrame();
        void notifyListeners(const platform::PlatformEvent& e);
        void releaseAllHeld();
        // Checkt de InputTrigger en returned de juiste uitkomst
        bool checkAction(const std::string& action, InputTrigger trigger) const;

        platform::IInputSource& source_;
        InputState state_;
        InputHandler inputHandler_;
        ActionMapper actionMapper_;

        bool quitRequested_{false};
        std::vector<platform::WindowEvent> windowEvents_;

        ListenersList<IKeyListener> keyListeners_;
        ListenersList<IMouseListener> mouseListeners_;
    };
} // namespace engine::subsystems
