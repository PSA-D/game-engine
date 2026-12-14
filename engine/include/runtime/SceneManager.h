#pragma once

#include "EventBus.h"
#include "Scene.h"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace engine
{
    class GameObject;

    // Event voor het activeren van een scene (voor EventBus)
    struct SceneActivated
    {
        Scene* scene;
    };

    // Event voor het deactiveren van een scene (voor EventBus)
    struct SceneDeactivated
    {
        std::uint64_t sceneId;
        std::string sceneName;
    };

    class SceneManager
    {
    public:
        explicit SceneManager(EventBus& eventBus);
        ~SceneManager();

        SceneManager(const SceneManager&) = delete;
        auto operator=(const SceneManager&) -> SceneManager& = delete;
        SceneManager(SceneManager&&) = delete;
        auto operator=(SceneManager&&) noexcept -> SceneManager& = delete;

        Scene& createScene(std::string_view name);
        bool activateScene(Scene& scene);
        bool unloadScene(Scene& scene);

        [[nodiscard]] std::vector<Scene*>& getActiveScenes() noexcept;
        [[nodiscard]] const std::vector<Scene*>& getActiveScenes() const noexcept;

        // Zoekt een GameObject in alle scenes
        [[nodiscard]] GameObject* findGameObject(std::uint64_t id) const;

        // Roept op alle scenes de processPendingDestruction() aan
        void processPendingDestruction() const;
        // Restart het actieve level als dat is aangevraagd
        void applyRequestedLevelRestart() const;

    private:
        bool deactivateScene(Scene& scene);

        EventBus& events_;
        std::vector<std::unique_ptr<Scene>> scenes_;
        std::vector<Scene*> activeScenes_{nullptr};

        std::uint64_t nextSceneId_{1};
        std::vector<std::uint64_t> pendingDestruction;
    };
} // namespace engine
