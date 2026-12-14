#include "runtime/SceneManager.h"

#include "runtime/GameObject.h"

#include <algorithm>
#include <utility>

namespace engine
{
    SceneManager::SceneManager(EventBus& eventBus)
        : events_(eventBus)
    {
    }

    SceneManager::~SceneManager() = default;

    Scene& SceneManager::createScene(std::string_view name)
    {
        auto scene = std::make_unique<Scene>(nextSceneId_++, std::string{name});
        Scene* result = scene.get();
        scenes_.push_back(std::move(scene));
        return *result;
    }

    bool SceneManager::activateScene(Scene& scene)
    {
        const auto found = std::ranges::find_if(
            scenes_, [&scene](const std::unique_ptr<Scene>& candidate) { return candidate.get() == &scene; });
        if (found == scenes_.end())
            return false;

        // Is de Scene al actief?
        if (std::ranges::find(activeScenes_, &scene) != activeScenes_.end())
            return true;

        activeScenes_.push_back(&scene);
        events_.publish(SceneActivated{&scene});
        return true;
    }

    bool SceneManager::deactivateScene(Scene& scene)
    {
        const auto activeFound = std::ranges::find(activeScenes_, &scene);
        if (activeFound == activeScenes_.end())
            return false;

        activeScenes_.erase(activeFound);
        events_.publish(SceneDeactivated{scene.getId(), scene.getName()});
        return true;
    }

    bool SceneManager::unloadScene(Scene& scene)
    {
        const auto found = std::ranges::find_if(
            scenes_, [&scene](const std::unique_ptr<Scene>& candidate) { return candidate.get() == &scene; });
        if (found == scenes_.end())
        {
            return false;
        }

        deactivateScene(scene);
        scenes_.erase(found);
        return true;
    }

    std::vector<Scene*>& SceneManager::getActiveScenes() noexcept
    {
        return activeScenes_;
    }
    const std::vector<Scene*>& SceneManager::getActiveScenes() const noexcept
    {
        return activeScenes_;
    }

    GameObject* SceneManager::findGameObject(std::uint64_t id) const
    {
        for (const Scene* activeScene : activeScenes_)
        {
            if (auto* found = activeScene->findGameObject(id))
            {
                return found;
            }
        }

        return nullptr;
    }

    void SceneManager::processPendingDestruction() const
    {
        for (const auto& scene : scenes_)
        {
            scene->processPendingDestruction();
        }
    }

    void SceneManager::applyRequestedLevelRestart() const
    {
        for (Scene* activeScene : activeScenes_)
        {
            activeScene->applyRequestedLevelRestart();
        }
    }
} // namespace engine
