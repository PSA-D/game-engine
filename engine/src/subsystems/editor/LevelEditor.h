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
    class PersistenceSubsystem;

    class LevelEditor
    {
    public:
        LevelEditor(SceneManager& sceneManagerRef, InputSubsystem& inputRef, PersistenceSubsystem& persistenceRef);

        // void registerPrefab(Prefab prefab);

        void update(float deltaTime);

        void toggleEditing();
        [[nodiscard]] bool isEditing() const noexcept;

        // bool saveLevel(const std::string& name);
        // bool loadLevel(const std::string& name);

    private:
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
        // std::optional<std::uint64_t> selectedId;
        // std::size_t prefabIndex{0};
        // bool dragging{false};
        // TransformData dragStart{};
        // float gridSize{1.0F};
    };
} // namespace engine::subsystems
