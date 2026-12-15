#pragma once

#include <string>

namespace engine::subsystems
{
    class IDebugUi;

    // Eén onderdeel van het debugscherm (bijvoorbeeld de FPS-counter of later de console).
    // Het DebugSubsystem roept update() elk frame aan, ook als het panel niet zichtbaar is,
    // en draw() alleen als het panel zichtbaar is.
    class DebugPanel
    {
    public:
        DebugPanel() = default;
        virtual ~DebugPanel() = default;

        DebugPanel(const DebugPanel&) = delete;
        auto operator=(const DebugPanel&) -> DebugPanel& = delete;
        DebugPanel(DebugPanel&&) = delete;
        auto operator=(DebugPanel&&) -> DebugPanel& = delete;

        [[nodiscard]] virtual std::string getName() const = 0;

        // Krijgt de ONgeschaalde deltaTime. Standaard doet een panel niets per frame.
        virtual void update(float /*deltaTime*/) {}

        virtual void draw(IDebugUi& ui) = 0;

        [[nodiscard]] bool isVisible() const noexcept
        {
            return visible;
        }

        void setVisible(bool value) noexcept
        {
            visible = value;
        }

    private:
        bool visible{false};
    };
} // namespace engine::subsystems
