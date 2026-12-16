#include "core/Engine.h"

#include "core/EngineImpl.h"

namespace engine
{
    Engine::Engine(const EngineConfig& config)
        : impl(std::make_unique<EngineImpl>(config))
    {
    }

    Engine::~Engine() = default;

    void Engine::run() const
    {
        impl->run();
    }

    SceneManager& Engine::getSceneManager() const
    {
        return impl->getSceneManager();
    }

    void Engine::toggleEditing() const
    {
        impl->toggleEditing();
    }
} // namespace engine
