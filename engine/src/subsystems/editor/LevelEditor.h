#pragma once

#include "EditMode.h"
#include "Prefab.h"
#include "TransformData.h"
#include "runtime/GameObject.h"
#include "runtime/Level.h"
#include "runtime/Region.h"
#include "runtime/Scene.h"
#include "runtime/SceneManager.h"
#include "utils/Vector2.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace engine::subsystems
{
    class InputSubsystem;
    class IDebugUi;
    class PersistenceSubsystem;

    class LevelEditor
    {
    public:
        LevelEditor(SceneManager& sceneManagerRef, InputSubsystem& inputRef, PersistenceSubsystem& persistenceRef);

        void registerPrefab(Prefab prefab);

        void update(float dt);
        // Tekent de Editor UI
        void draw(IDebugUi& ui);

        void toggleEditing();
        [[nodiscard]] bool isEditing() const noexcept;

        bool saveLevel(const std::string& name) const;
        bool loadLevel(const std::string& name);

        bool selectObject(std::uint64_t id);
        [[nodiscard]] GameObject* selectedObject() const;
        GameObject* createObject(const std::string& name, std::optional<std::size_t> prefabIndex = std::nullopt);

    private:
        [[nodiscard]] Region* activeRegion() const;
        void drawInteractive(IDebugUi& ui);
        void drawGameObjectData(GameObject* object, IDebugUi& ui);

        // void handleShortcuts(Scene& scene);
        // void handleMouse(Scene& scene);
        // void switchRegion(Level& level, int step);
        //
        // [[nodiscard]] std::optional<std::uint64_t> findAt(Region& region, Vector2 worldPos) const;
        // [[nodiscard]] Vector2 screenToWorld(Scene& scene, Vector2 screenPos) const;
        // [[nodiscard]] Vector2 snap(Vector2 position) const;

        SceneManager& sceneManager;
        InputSubsystem& input;
        PersistenceSubsystem& persistence;

        std::vector<Prefab> prefabs;

        bool editing{false};
        // EditMode mode{EditMode::Select};
        std::optional<std::uint64_t> selectedId;
        // std::size_t prefabIndex{0};
        // bool dragging{false};
        // TransformData dragStart{};
        // float gridSize{1.0F};

        std::string levelName;
        std::string objectName{"GameObject"};
        std::string status;
    };
} // namespace engine::subsystems
