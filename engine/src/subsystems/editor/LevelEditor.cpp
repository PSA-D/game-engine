#include "LevelEditor.h"

namespace engine::subsystems
{
    void LevelEditor::update(float dt) {}

    void LevelEditor::toggleEditing()
    {
        editing = !editing;
    }

    bool LevelEditor::isEditing() const noexcept
    {
        return editing;
    }
} // namespace engine::subsystems
