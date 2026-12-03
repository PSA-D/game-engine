#include "core/EngineImpl.h"

#include "CompositionRoot.h"
#include "core/facades/PersistenceFacadeBinding.h"
#include "facades/InputFacadeBinding.h"
#include "subsystems/persistence/JsonSaveStrategy.h"

#include <iostream>

namespace engine
{
    EngineImpl::EngineImpl(const EngineConfig& config)
        : factory(core::createPlatformFactory(config.platformBackend))
        , window(factory->createWindow(core::makeWindowConfig(config)))
        , renderer(factory->createRenderer(*window))
        , inputSource(factory->createInputSource(*window))
        , paths(factory->createPlatformPaths())
        , input(*inputSource)
        , persistence(std::make_unique<subsystems::JsonSaveStrategy>(), *paths, componentRegistry)
        , render(*renderer)
        , sceneManager(eventBus)
        , gameLoop(
              sceneManager, input, physics, animation, audio, render, ai, ui, debug, editor, config.targetFrameRate)
    {
        bindInputFacade(input);

        bindPersistenceFacade(persistence);

        const Size size = window->getSize();
        std::cout << "[Engine] Venster aangemaakt: '" << window->getTitle() << "' " << size.width << "x" << size.height
                  << '\n';
    }

    EngineImpl::~EngineImpl()
    {
        unbindPersistenceFacade();
        unbindInputFacade();
        std::cout << "[Engine] Afsluiten\n";
    }

    void EngineImpl::run()
    {
        std::cout << "[Engine] '" << window->getTitle() << "' gestart\n";
        gameLoop.run();
    }

    std::unique_ptr<platform::ITexture> EngineImpl::createTexture(const ImageData& data)
    {
        return renderer->createTexture(data);
    }

    SceneManager& EngineImpl::getSceneManager() noexcept
    {
        return sceneManager;
    }
} // namespace engine
