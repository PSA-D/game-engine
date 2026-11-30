#include "core/EngineImpl.h"

#include "CompositionRoot.h"
#include "subsystems/persistence/JsonSaveStrategy.h"

#include <iostream>

namespace engine
{
    EngineImpl::EngineImpl(const EngineConfig& config)
        : factory(core::createPlatformFactory(config.platformBackend))
        , window(factory->createWindow(core::makeWindowConfig(config)))
        , inputSource(factory->createInputSource(*window))
        , paths(factory->createPlatformPaths())
        , input(*inputSource)
        , sceneManager(eventBus)
        , gameLoop(
              sceneManager, input, physics, animation, audio, render, ai, ui, debug, editor, config.targetFrameRate)
    {
        persistence = std::make_unique<subsystems::PersistenceSubsystem>(
            std::make_unique<subsystems::JsonSaveStrategy>(), *paths, componentRegistry);
        Persistence::setSystem(persistence.get());

        const Size size = window->getSize();
        std::cout << "[Engine] Venster aangemaakt: '" << window->getTitle() << "' " << size.width << "x" << size.height
                  << '\n';
    }

    EngineImpl::~EngineImpl()
    {
        std::cout << "[Engine] Afsluiten\n";
    }

    void EngineImpl::run()
    {
        std::cout << "[Engine] '" << window->getTitle() << "' gestart\n";
        gameLoop.run();
    }

    SceneManager& EngineImpl::getSceneManager() noexcept
    {
        return sceneManager;
    }
} // namespace engine
