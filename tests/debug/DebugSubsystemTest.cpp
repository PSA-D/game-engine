#include "subsystems/debug/DebugSubsystem.h"

#include "SpyDebugUi.h"
#include "subsystems/debug/FpsCounter.h"
#include "subsystems/debug/NullDebugUi.h"
#include "subsystems/input/InputSubsystem.h"
#include "support/FakeInputSource.h"

#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace engine::subsystems
{
    namespace
    {
        constexpr float frame60{1.0F / 60.0F};

        // Bouwt een DebugSubsystem met een SpyDebugUi en een nep-inputbron.
        // De spy blijft bereikbaar via `ui`, ook al is hij eigendom van het DebugSubsystem.
        struct Fixture
        {
            explicit Fixture(KeyCode toggleKey = DebugSubsystem::defaultToggleKey)
                : debug(makeSpy(), input, toggleKey)
            {
            }

            // Eén frame zoals de GameLoop het doet: input → debug.update → debug.render.
            void frame(float deltaTime = frame60)
            {
                input.update();
                debug.update(deltaTime);
                ui->clear();
                debug.render();
            }

            // Toets indrukken (één frame) en loslaten (één frame).
            void press(KeyCode key)
            {
                source.pushKey(key, true);
                frame();
                source.pushKey(key, false);
                frame();
            }

            [[nodiscard]] bool fpsShown() const
            {
                return ui->drewOverlay();
            }

            testing::FakeInputSource source;
            InputSubsystem input{source};
            testing::SpyDebugUi* ui{nullptr};
            DebugSubsystem debug;

        private:
            std::unique_ptr<IDebugUi> makeSpy()
            {
                auto spy = std::make_unique<testing::SpyDebugUi>();
                ui = spy.get();
                return spy;
            }
        };

        // Panel waarmee getest wordt dat update() ook onzichtbare panels bijwerkt.
        class CountingPanel : public DebugPanel
        {
        public:
            explicit CountingPanel(int& updates)
                : updates(updates)
            {
            }

            [[nodiscard]] std::string getName() const override
            {
                return "Counting";
            }

            void update(float /*deltaTime*/) override
            {
                ++updates;
            }

            void draw(IDebugUi& ui) override
            {
                ui.beginWindow("Counting");
                ui.endWindow();
            }

        private:
            int& updates;
        };
    } // namespace

    TEST_CASE("DebugSubsystem toont de FPS-counter niet bij het opstarten", "[unit][debug]")
    {
        Fixture f;

        f.frame();

        const std::vector<std::string> expected{"beginFrame", "endFrame"};
        CHECK(f.ui->calls == expected);
    }

    TEST_CASE("DebugSubsystem zet de FPS-counter aan met F3", "[unit][debug]")
    {
        Fixture f;

        f.source.pushKey(KeyCode::F3, true);
        f.frame();

        CHECK(f.fpsShown());
        CHECK(f.ui->calls.front() == "beginFrame");
        CHECK(f.ui->calls.back() == "endFrame");
    }

    TEST_CASE("DebugSubsystem toont de FPS-counter rechtsboven", "[unit][debug]")
    {
        Fixture f;

        f.press(KeyCode::F3);

        CHECK(f.ui->count("beginOverlay:FPS:TopRight") == 1);
        CHECK(f.ui->count("text:FPS: ") == 1);
    }

    TEST_CASE("DebugSubsystem: elke beginOverlay heeft een endWindow", "[unit][debug]")
    {
        Fixture f;

        f.press(KeyCode::F3);

        CHECK(f.ui->count("beginOverlay") + f.ui->count("beginWindow") == f.ui->count("endWindow"));
    }

    TEST_CASE("DebugSubsystem zet de FPS-counter weer uit met een tweede F3", "[unit][debug]")
    {
        Fixture f;

        f.press(KeyCode::F3);
        REQUIRE(f.fpsShown());

        f.press(KeyCode::F3);

        CHECK_FALSE(f.fpsShown());
    }

    TEST_CASE("DebugSubsystem kan de FPS-counter meerdere keren aan- en uitzetten", "[unit][debug]")
    {
        Fixture f;

        for (int i = 1; i <= 6; ++i)
        {
            f.press(KeyCode::F3);
            const bool expectShown = (i % 2) == 1;
            CHECK(f.fpsShown() == expectShown);
        }
    }

    TEST_CASE("DebugSubsystem wisselt maar één keer als F3 ingedrukt blijft", "[unit][debug]")
    {
        Fixture f;

        f.source.pushKey(KeyCode::F3, true);
        f.frame();
        for (int i = 0; i < 10; ++i)
        {
            f.source.pushKey(KeyCode::F3, true, true); // herhaal-events van het OS
            f.frame();
        }

        CHECK(f.fpsShown());
    }

    TEST_CASE("DebugSubsystem reageert niet op andere toetsen", "[unit][debug]")
    {
        Fixture f;

        f.press(KeyCode::F1);
        f.press(KeyCode::Space);
        f.press(KeyCode::F4);

        CHECK_FALSE(f.fpsShown());
    }

    TEST_CASE("DebugSubsystem gebruikt de ingestelde toggle-toets", "[unit][debug]")
    {
        Fixture f{KeyCode::F1};

        CHECK(f.debug.getToggleKey() == KeyCode::F1);

        f.press(KeyCode::F3);
        CHECK_FALSE(f.fpsShown());

        f.press(KeyCode::F1);
        CHECK(f.fpsShown());
    }

    TEST_CASE("DebugSubsystem meet de FPS ook als de counter uit staat", "[unit][debug]")
    {
        Fixture f;

        for (int i = 0; i < 20; ++i)
            f.frame(frame60);

        f.source.pushKey(KeyCode::F3, true);
        f.frame(frame60);

        CHECK(f.ui->count("text:FPS: 60 (16.7 ms)") == 1);
    }

    TEST_CASE("DebugSubsystem werkt onzichtbare panels ook bij", "[unit][debug]")
    {
        Fixture f;
        int updates = 0;
        f.debug.registerPanel(std::make_unique<CountingPanel>(updates));

        f.frame();
        f.frame();
        f.frame();

        CHECK(updates == 3);
        CHECK(f.ui->count("beginWindow:Counting") == 0);
    }

    TEST_CASE("DebugSubsystem::togglePanel werkt op naam", "[unit][debug]")
    {
        Fixture f;
        int updates = 0;
        f.debug.registerPanel(std::make_unique<CountingPanel>(updates));

        f.debug.togglePanel("Counting");
        f.frame();

        CHECK(f.ui->count("beginWindow:Counting") == 1);
        CHECK_FALSE(f.fpsShown());

        f.debug.togglePanel(FpsCounter::panelName);
        f.frame();

        CHECK(f.fpsShown());
    }

    TEST_CASE("DebugSubsystem: een onbekend panel of nullptr geeft geen fout", "[unit][debug]")
    {
        Fixture f;

        CHECK_NOTHROW(f.debug.togglePanel("bestaat-niet"));
        CHECK_NOTHROW(f.debug.registerPanel(nullptr));
        CHECK_NOTHROW(f.frame());
    }

    TEST_CASE("DebugSubsystem::wantsInputCapture volgt de debug-UI", "[unit][debug]")
    {
        Fixture f;

        CHECK_FALSE(f.debug.wantsInputCapture());

        f.ui->captureKeyboard = true;
        CHECK(f.debug.wantsInputCapture());

        f.ui->captureKeyboard = false;
        f.ui->captureMouse = true;
        CHECK(f.debug.wantsInputCapture());
    }

    TEST_CASE("DebugSubsystem met NullDebugUi geeft geen fouten", "[unit][debug]")
    {
        testing::FakeInputSource source;
        InputSubsystem input{source};
        DebugSubsystem debug{std::make_unique<NullDebugUi>(), input};

        for (int i = 0; i < 100; ++i)
        {
            if (i % 10 == 0)
                source.pushKey(KeyCode::F3, (i % 20) == 0);

            input.update();
            CHECK_NOTHROW(debug.update(frame60));
            CHECK_NOTHROW(debug.render());
        }

        CHECK_FALSE(debug.wantsInputCapture());
    }

    TEST_CASE("NullDebugUi interactieve controls veranderen niets", "[unit][debug]")
    {
        NullDebugUi ui;
        float number = 42.0F;
        std::string value = "ongewijzigd";

        CHECK_FALSE(ui.button("button"));
        CHECK_FALSE(ui.selectable("selected", true));
        CHECK_FALSE(ui.selectable("unselected", false));
        CHECK_FALSE(ui.inputFloat("number", number));
        CHECK_FALSE(ui.inputText("value", value));
        CHECK(number == 42.0F);
        CHECK(value == "ongewijzigd");
    }

    TEST_CASE("DebugSubsystem zonder debug-UI (nullptr) valt terug op NullDebugUi", "[unit][debug]")
    {
        testing::FakeInputSource source;
        InputSubsystem input{source};
        DebugSubsystem debug{nullptr, input};

        source.pushKey(KeyCode::F3, true);
        input.update();

        CHECK_NOTHROW(debug.update(frame60));
        CHECK_NOTHROW(debug.render());
        CHECK_FALSE(debug.wantsInputCapture());
    }
} // namespace engine::subsystems
