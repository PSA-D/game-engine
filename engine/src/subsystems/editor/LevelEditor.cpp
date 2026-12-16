#include "LevelEditor.h"

namespace engine::subsystems
{
    LevelEditor::LevelEditor(SceneManager& sceneManagerRef,
                             InputSubsystem& inputRef,
                             PersistenceSubsystem& persistenceRef)
        : sceneManager(sceneManagerRef)
        , input(inputRef)
        , persistence(persistenceRef)
    {
    }

    void LevelEditor::update(float dt)
    {
        (void)dt;
    }

    void LevelEditor::toggleEditing()
    {
        editing = !editing;
    }

    bool LevelEditor::isEditing() const noexcept
    {
        return editing;
    }
} // namespace engine::subsystems
