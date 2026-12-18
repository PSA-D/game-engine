#include "LevelEditor.h"

#include "subsystems/debug/IDebugUi.h"
#include "subsystems/persistence/PersistenceSubsystem.h"

#include <utility>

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

    void LevelEditor::registerPrefab(Prefab prefab)
    {
        prefabs.push_back(std::move(prefab));
    }

    Region* LevelEditor::activeRegion() const
    {
        auto* scene = sceneManager.getActiveScene();
        auto* level = scene != nullptr ? scene->getActiveLevel() : nullptr;
        return level != nullptr ? level->getActiveRegion() : nullptr;
    }

    bool LevelEditor::selectObject(std::uint64_t id)
    {
        auto* region = activeRegion();
        auto* object = region != nullptr ? region->findGameObject(id) : nullptr;
        if (object == nullptr || object->isPendingDestroy())
        {
            selectedId.reset();
            return false;
        }

        selectedId = id;
        return true;
    }

    GameObject* LevelEditor::selectedObject() const
    {
        auto* region = activeRegion();
        auto* object = region != nullptr && selectedId ? region->findGameObject(*selectedId) : nullptr;

        if (object != nullptr && !object->isPendingDestroy())
            return object;

        return nullptr;
    }

    GameObject* LevelEditor::createObject(const std::string& name, std::optional<std::size_t> prefabIndex)
    {
        auto* region = activeRegion();
        if (region == nullptr || (prefabIndex && *prefabIndex >= prefabs.size()))
            return nullptr;

        auto& object = region->createGameObject(name);
        if (prefabIndex && prefabs.at(*prefabIndex).setup)
            prefabs.at(*prefabIndex).setup(object);

        selectedId = object.getId();
        return &object;
    }

    bool LevelEditor::saveLevel(const std::string& name) const
    {
        auto* scene = sceneManager.getActiveScene();
        const auto* level = scene != nullptr ? scene->getActiveLevel() : nullptr;
        return level != nullptr && persistence.saveLevel(name, *level);
    }

    bool LevelEditor::loadLevel(const std::string& name)
    {
        auto* scene = sceneManager.getActiveScene();
        if (scene == nullptr)
            return false;

        auto level = persistence.loadLevel(name);
        if (!level)
            return false;

        selectedId.reset();
        scene->replaceLevel(std::move(level));
        return true;
    }

    void LevelEditor::drawInteractive(IDebugUi& ui)
    {
        ui.text("Saving skips unregistered components.");

        ui.inputText("Level name", levelName);
        if (ui.button("Save"))
            status = saveLevel(levelName) ? "Level saved" : "Save failed";
        if (ui.button("Load"))
            status = loadLevel(levelName) ? "Level loaded" : "Load failed";
        if (!status.empty())
            ui.text(status);

        auto* region = activeRegion();
        if (region == nullptr)
        {
            ui.text("No active region");
            return;
        }
        ui.inputText("Object name", objectName);
        if (ui.button("Create object"))
            createObject(objectName);
        for (std::size_t i = 0; i < prefabs.size(); ++i)
            if (ui.button("Create " + prefabs.at(i).name + "##prefab" + std::to_string(i)))
                createObject(objectName, i);

        for (auto* object : region->getGameObjects())
        {
            if (!object->isPendingDestroy() &&
                ui.selectable(object->getName() + "##object" + std::to_string(object->getId()),
                              selectedId && *selectedId == object->getId()))
                selectObject(object->getId());
        }
        if (auto* object = selectedObject())
        {
            drawGameObjectData(object, ui);
        }
    }

    void LevelEditor::drawGameObjectData(GameObject* object, IDebugUi& ui)
    {
        auto& transform = object->getTransform();
        auto data = TransformData{}.capture(transform);

        ui.text("Transform");

        bool changed = ui.inputFloat("Position X", data.position.x);
        changed = changed || ui.inputFloat("Position Y", data.position.y);
        changed = changed || ui.inputFloat("Rotation", data.rotation);
        changed = changed || ui.inputFloat("Scale X", data.scale.x);
        changed = changed || ui.inputFloat("Scale Y", data.scale.y);

        if (changed)
            data.applyTo(transform);
    }

    void LevelEditor::draw(IDebugUi& ui)
    {
        if (!editing)
            return;

        ui.beginWindow("Level Editor");
        // Slaat de editor af als er op de knop wordt geklikt.
        if (ui.button("Exit editor"))
            toggleEditing();

        drawInteractive(ui);
        ui.endWindow();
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
