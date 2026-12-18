#pragma once

#include "subsystems/debug/DebugPanel.h"
#include "subsystems/debug/IDebugUi.h"
#include "utils/KeyCode.h"

#include <memory>
#include <string>
#include <vector>

namespace engine::subsystems
{
    class InputSubsystem;
    class LevelEditor;

    // Beheert de debug-panels (nu de FPS-counter) en tekent ze via een IDebugUi.
    //
    // update(): als de toggle-toets dit frame is ingedrukt → togglePanel("FPS"),
    //           daarna update() op ALLE panels, ook onzichtbare, zodat de FPS al klopt bij aanzetten.
    //           Krijgt de ONgeschaalde deltaTime, zodat de meting ook bij timeScale = 0 werkt.
    // render(): ui.beginFrame() → draw() op de zichtbare panels → ui.endFrame().
    class DebugSubsystem
    {
    public:
        static constexpr KeyCode defaultToggleKey{KeyCode::F3};

        // De FpsCounter wordt hier al geregistreerd (onzichtbaar).
        // Bij ui == nullptr wordt een NullDebugUi gebruikt.
        DebugSubsystem(std::unique_ptr<IDebugUi> ui, InputSubsystem& input, KeyCode toggleKey = defaultToggleKey);

        void update(float deltaTime);
        void render(LevelEditor* editor = nullptr);

        // Voegt een panel toe (onzichtbaar, tenzij het panel zelf anders aangeeft). nullptr wordt genegeerd.
        void registerPanel(std::unique_ptr<DebugPanel> panel);

        // Zet het panel met deze naam aan of uit. Een onbekende naam doet niets.
        void togglePanel(const std::string& name);

        // true als de debug-UI toetsenbord of muis voor zichzelf wil (bijv. een invoerveld).
        [[nodiscard]] bool wantsInputCapture() const;

        [[nodiscard]] KeyCode getToggleKey() const noexcept;

    private:
        [[nodiscard]] DebugPanel* findPanel(const std::string& name);

        std::unique_ptr<IDebugUi> ui;
        InputSubsystem& input;
        KeyCode toggleKey;
        std::vector<std::unique_ptr<DebugPanel>> panels;
    };
} // namespace engine::subsystems
