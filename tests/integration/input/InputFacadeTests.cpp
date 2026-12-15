#include "core/EngineConfig.h"
#include "core/EngineImpl.h"
#include "facades/InputFacade.h"
#include "utils/KeyCode.h"

#include <SDL3/SDL.h>
#include <catch2/catch_test_macros.hpp>

using namespace engine;

namespace
{
    struct SdlGuard
    {
        SdlGuard()
        {
            SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
            if (!SDL_Init(SDL_INIT_VIDEO))
                FAIL("SDL_Init failed: " << SDL_GetError());
        }

        ~SdlGuard()
        {
            SDL_SetEventEnabled(SDL_EVENT_WINDOW_FOCUS_LOST, true);
            SDL_SetEventEnabled(SDL_EVENT_WINDOW_FOCUS_GAINED, true);
            SDL_QuitSubSystem(SDL_INIT_VIDEO);
        }

        SdlGuard(const SdlGuard&) = delete;
        SdlGuard& operator=(const SdlGuard&) = delete;
    };

    class RebindCaptureListener : public IKeyListener
    {
    public:
        explicit RebindCaptureListener(std::string action)
            : action_(std::move(action))
        {
        }

        void onKeyDown(KeyCode key) override
        {
            if (rebound_)
                return;

            InputFacade::clearBindings(action_);
            InputFacade::bindAction(action_, key);
            rebound_ = true;
        }

        void onKeyUp(KeyCode /*key*/) override {}

    private:
        std::string action_;
        bool rebound_ = false;
    };

    void pushKeyEvent(SDL_Scancode scancode, bool down)
    {
        SDL_Event event{};
        event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        event.key.scancode = scancode;
        event.key.down = down;
        event.key.repeat = false;
        SDL_PushEvent(&event);
    }

    void pushMouseButtonEvent(Uint8 button, bool down, float x = 0.0f, float y = 0.0f)
    {
        SDL_Event event{};
        event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.button = button;
        event.button.down = down;
        event.button.x = x;
        event.button.y = y;
        SDL_PushEvent(&event);
    }

    void pushMouseMotionEvent(float x, float y, float xrel, float yrel)
    {
        SDL_Event event{};
        event.type = SDL_EVENT_MOUSE_MOTION;
        event.motion.x = x;
        event.motion.y = y;
        event.motion.xrel = xrel;
        event.motion.yrel = yrel;
        SDL_PushEvent(&event);
    }

    void pushMouseWheelEvent(float x, float y)
    {
        SDL_Event event{};
        event.type = SDL_EVENT_MOUSE_WHEEL;
        event.wheel.x = x;
        event.wheel.y = y;
        SDL_PushEvent(&event);
    }

    void pushQuitEvent()
    {
        SDL_Event event{};
        event.type = SDL_EVENT_QUIT;
        REQUIRE(SDL_PushEvent(&event));
    }

    // Removes the OS noise that a freshly created window produces, so that only the
    // events pushed by the test reach the InputSubsystem. Call right after creating the engine.
    void silenceWindowNoise()
    {
        // The test never pushes focus events, so the OS can't produce them either.
        SDL_SetEventEnabled(SDL_EVENT_WINDOW_FOCUS_LOST, false);
        SDL_SetEventEnabled(SDL_EVENT_WINDOW_FOCUS_GAINED, false);

        // Drop whatever the window creation already queued.
        SDL_PumpEvents();
        SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    }

    void restoreWindowNoise()
    {
        SDL_SetEventEnabled(SDL_EVENT_WINDOW_FOCUS_LOST, true);
        SDL_SetEventEnabled(SDL_EVENT_WINDOW_FOCUS_GAINED, true);
    }

    class SpyKeyListener : public IKeyListener
    {
    public:
        int pressedCount = 0;
        int releasedCount = 0;
        KeyCode lastKey = KeyCode::Unknown;

        void onKeyDown(KeyCode key) override
        {
            ++pressedCount;
            lastKey = key;
        }

        void onKeyUp(KeyCode) override
        {
            ++releasedCount;
        }
    };
} // namespace

TEST_CASE("InputFacade integration with EngineImpl and SDL3 backend", "[input][facade][integration]")
{
    SdlGuard sdl;

    EngineConfig config{};
    config.platformBackend = PlatformBackend::SDL3;

    EngineImpl engine{config};
    silenceWindowNoise();

    SECTION("Keyboard press propagates to InputFacade during run()")
    {
        pushKeyEvent(SDL_SCANCODE_SPACE, true);
        pushQuitEvent();

        engine.run();

        REQUIRE(InputFacade::getKey(KeyCode::Space));
        REQUIRE(InputFacade::getKeyDown(KeyCode::Space));
        REQUIRE_FALSE(InputFacade::getKeyUp(KeyCode::Space));
    }

    SECTION("Mouse button press propagates to InputFacade during run()")
    {
        pushMouseButtonEvent(SDL_BUTTON_LEFT, true);
        pushQuitEvent();

        engine.run();

        REQUIRE(InputFacade::getMouseButton(MouseButton::Left));
        REQUIRE(InputFacade::getMouseButtonDown(MouseButton::Left));
        REQUIRE_FALSE(InputFacade::getMouseButtonUp(MouseButton::Left));
    }

    SECTION("Mouse motion and wheel events propagate to InputFacade during run()")
    {
        pushMouseMotionEvent(320.0f, 180.0f, 15.0f, -10.0f);
        pushMouseWheelEvent(0.0f, 2.0f);
        pushQuitEvent();

        engine.run();

        const Vector2 pos = InputFacade::getMousePosition();
        REQUIRE(pos.x == 320.0f);
        REQUIRE(pos.y == 180.0f);

        const Vector2 delta = InputFacade::getMouseDelta();
        REQUIRE(delta.x == 15.0f);
        REQUIRE(delta.y == -10.0f);

        const Vector2 wheel = InputFacade::getMouseWheel();
        REQUIRE(wheel.x == 0.0f);
        REQUIRE(wheel.y == 2.0f);
    }

    SECTION("Key listener receives key down and key up events through full SDL3 pipeline")
    {
        SpyKeyListener listener;
        InputFacade::addKeyListener(&listener);

        pushKeyEvent(SDL_SCANCODE_W, true);
        pushKeyEvent(SDL_SCANCODE_W, false);
        pushQuitEvent();

        engine.run();

        REQUIRE(listener.pressedCount == 1);
        REQUIRE(listener.releasedCount == 1);
        REQUIRE(listener.lastKey == KeyCode::W);

        InputFacade::removeKeyListener(&listener);
    }

    SECTION("Bound keyboard action propagates to InputFacade during run()")
    {
        InputFacade::bindAction("Jump", KeyCode::Space);

        pushKeyEvent(SDL_SCANCODE_SPACE, true);
        pushQuitEvent();

        engine.run();

        REQUIRE(InputFacade::getAction("Jump"));
        REQUIRE(InputFacade::getActionDown("Jump"));
        REQUIRE_FALSE(InputFacade::getActionUp("Jump"));

        InputFacade::clearBindings("Jump");
    }

    SECTION("Bound mouse button action propagates to InputFacade during run()")
    {
        InputFacade::bindAction("Jump", MouseButton::Left);

        pushMouseButtonEvent(SDL_BUTTON_LEFT, true);
        pushQuitEvent();

        engine.run();

        REQUIRE(InputFacade::getAction("Jump"));
        REQUIRE(InputFacade::getActionDown("Jump"));
        REQUIRE_FALSE(InputFacade::getActionUp("Jump"));

        InputFacade::clearBindings("Jump");
    }

    SECTION("Action up triggers when bound input is released")
    {
        InputFacade::bindAction("Jump", KeyCode::Space);

        pushKeyEvent(SDL_SCANCODE_SPACE, true);
        pushKeyEvent(SDL_SCANCODE_SPACE, false);
        pushQuitEvent();

        engine.run();

        REQUIRE_FALSE(InputFacade::getAction("Jump"));
        REQUIRE(InputFacade::getActionUp("Jump"));

        InputFacade::clearBindings("Jump");
    }

    SECTION("unbindAction stops only the unbound input from triggering the action")
    {
        InputFacade::bindAction("Jump", KeyCode::Space);
        InputFacade::bindAction("Jump", MouseButton::Left);
        InputFacade::unbindAction("Jump", KeyCode::Space);

        pushKeyEvent(SDL_SCANCODE_SPACE, true);
        pushMouseButtonEvent(SDL_BUTTON_LEFT, true);
        pushQuitEvent();

        engine.run();

        // KeyCode::Space was unbound, so MouseButton::Left is what triggered it
        REQUIRE(InputFacade::getAction("Jump"));
        REQUIRE(InputFacade::getActionDown("Jump"));

        InputFacade::clearBindings("Jump");
    }

    SECTION("clearBindings prevents bound inputs from triggering the action")
    {
        InputFacade::bindAction("Jump", KeyCode::Space);
        InputFacade::bindAction("Jump", MouseButton::Left);
        InputFacade::clearBindings("Jump");

        pushKeyEvent(SDL_SCANCODE_SPACE, true);
        pushMouseButtonEvent(SDL_BUTTON_LEFT, true);
        pushQuitEvent();

        engine.run();

        REQUIRE_FALSE(InputFacade::getAction("Jump"));
        REQUIRE_FALSE(InputFacade::getActionDown("Jump"));
    }

    SECTION("Remapping an action stops the old key and activates the new key")
    {
        InputFacade::bindAction("Jump", KeyCode::Space);

        // Player remaps "Jump" from Space to W
        REQUIRE(InputFacade::unbindAction("Jump", KeyCode::Space));
        InputFacade::bindAction("Jump", KeyCode::W);

        // Old key (Space) no longer triggers "Jump"
        pushKeyEvent(SDL_SCANCODE_SPACE, true);
        pushQuitEvent();
        engine.run();

        REQUIRE_FALSE(InputFacade::getAction("Jump"));
        REQUIRE_FALSE(InputFacade::getActionDown("Jump"));

        InputFacade::clearBindings("Jump");
    }

    SECTION("New key triggers action after remapping")
    {
        InputFacade::bindAction("Jump", KeyCode::Space);

        REQUIRE(InputFacade::unbindAction("Jump", KeyCode::Space));
        InputFacade::bindAction("Jump", KeyCode::W);

        pushKeyEvent(SDL_SCANCODE_W, true);
        pushQuitEvent();
        engine.run();

        REQUIRE(InputFacade::getAction("Jump"));
        REQUIRE(InputFacade::getActionDown("Jump"));

        InputFacade::clearBindings("Jump");
    }

    SECTION("Interactive rebind flow captures next pressed key via IKeyListener")
    {
        InputFacade::bindAction("Jump", KeyCode::Space);

        RebindCaptureListener rebindListener{"Jump"};
        InputFacade::addKeyListener(&rebindListener);

        // Player presses Up arrow while rebind UI is listening
        pushKeyEvent(SDL_SCANCODE_UP, true);
        pushQuitEvent();
        engine.run();

        InputFacade::removeKeyListener(&rebindListener);

        // "Jump" is now bound to Up and active during this frame
        REQUIRE(InputFacade::getAction("Jump"));
        REQUIRE(InputFacade::getActionDown("Jump"));

        InputFacade::clearBindings("Jump");
    }

    restoreWindowNoise();
}
