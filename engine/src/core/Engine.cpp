#include "core/Engine.h"

#include "core/EngineImpl.h"

namespace engine
{
    Engine::Engine(const EngineConfig& config)
        : impl(std::make_unique<EngineImpl>(config))
    {
    }

    Engine::~Engine() = default;

    void Engine::run()
    {
        impl->run();
    }

    std::unique_ptr<platform::ITexture> Engine::createTexture(const ImageData& data)
    {
        return impl->createTexture(data);
    }

    SceneManager& Engine::getSceneManager()
    {
        return impl->getSceneManager();
    }
} // namespace engine
