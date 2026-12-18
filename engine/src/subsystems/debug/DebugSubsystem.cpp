#include "subsystems/debug/DebugSubsystem.h"

#include "subsystems/debug/FpsCounter.h"
#include "subsystems/debug/NullDebugUi.h"
#include "subsystems/editor/LevelEditor.h"
#include "subsystems/input/InputSubsystem.h"

#include <algorithm>
#include <utility>

namespace engine::subsystems
{
    DebugSubsystem::DebugSubsystem(std::unique_ptr<IDebugUi> ui, InputSubsystem& input, KeyCode toggleKey)
        : ui(ui != nullptr ? std::move(ui) : std::make_unique<NullDebugUi>())
        , input(input)
        , toggleKey(toggleKey)
    {
        registerPanel(std::make_unique<FpsCounter>());
    }

    void DebugSubsystem::update(float deltaTime)
    {
        if (input.getKeyDown(toggleKey))
            togglePanel(FpsCounter::panelName);

        for (const auto& panel : panels)
            panel->update(deltaTime);
    }

    void DebugSubsystem::render(LevelEditor* editor)
    {
        ui->beginFrame();

        for (const auto& panel : panels)
        {
            if (panel->isVisible())
                panel->draw(*ui);
        }

        if (editor != nullptr && editor->isEditing())
            editor->draw(*ui);

        ui->endFrame();
    }

    void DebugSubsystem::registerPanel(std::unique_ptr<DebugPanel> panel)
    {
        if (panel != nullptr)
            panels.push_back(std::move(panel));
    }

    void DebugSubsystem::togglePanel(const std::string& name)
    {
        if (DebugPanel* panel = findPanel(name))
            panel->setVisible(!panel->isVisible());
    }

    bool DebugSubsystem::wantsInputCapture() const
    {
        return ui->wantsCaptureKeyboard() || ui->wantsCaptureMouse();
    }

    KeyCode DebugSubsystem::getToggleKey() const noexcept
    {
        return toggleKey;
    }

    DebugPanel* DebugSubsystem::findPanel(const std::string& name)
    {
        const auto it = std::ranges::find_if(panels, [&name](const auto& panel) { return panel->getName() == name; });
        return it != panels.end() ? it->get() : nullptr;
    }
} // namespace engine::subsystems
