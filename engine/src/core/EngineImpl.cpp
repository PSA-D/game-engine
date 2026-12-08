#include "core/EngineImpl.h"

#include "CompositionRoot.h"
#include "core/facades/AudioBinding.h"
#include "core/facades/PersistenceFacadeBinding.h"
#include "facades/InputFacadeBinding.h"
#include "subsystems/audio/MusicContextConfig.h"
#include "subsystems/persistence/JsonSaveStrategy.h"

#include <iostream>

namespace engine
{
    EngineImpl::EngineImpl(const EngineConfig& config)
        : factory(core::createPlatformFactory(config.platformBackend))
        , window(factory->createWindow(core::makeWindowConfig(config)))
        , renderer(factory->createRenderer(*window))
        , inputSource(factory->createInputSource(*window))
        , audioBackend(factory->createAudioBackend())
        , paths(factory->createPlatformPaths())

        , assets(*renderer, *audioBackend, *paths)

        , input(*inputSource)

        , audio(*audioBackend, assets)

        , persistence(std::make_unique<subsystems::JsonSaveStrategy>(), *paths, componentRegistry)

        , sceneManager(eventBus)

        , gameLoop(
              sceneManager, input, physics, animation, audio, render, ai, ui, debug, editor, config.targetFrameRate)
    {
        bindInputFacade(input);
        bindPersistenceFacade(persistence);
        bindAudio(audio);
        subsystems::configureDefaultMusicContexts(audio);
        audio.bindEventBus(eventBus);

        const Size size = window->getSize();

        std::cout << "[Engine] Venster aangemaakt: '" << window->getTitle() << "' " << size.width << "x" << size.height
                  << '\n';
    }

    EngineImpl::~EngineImpl()
    {
        audio.unbindEventBus();
        unbindAudio();
        unbindPersistenceFacade();
        unbindInputFacade();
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
