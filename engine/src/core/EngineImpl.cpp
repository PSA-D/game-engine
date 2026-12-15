#include "core/EngineImpl.h"

#include "CompositionRoot.h"
#include "core/facades/AssetsFacadeBinding.h"
#include "core/facades/AudioBinding.h"
#include "core/facades/PersistenceFacadeBinding.h"
#include "facades/InputFacadeBinding.h"
#include "facades/TweenFacadeBinding.h"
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
        , imageLoader(factory->createImageLoader())
        , assets(*renderer, *imageLoader, *audioBackend, *paths)
        , input(*inputSource)
        , render(*renderer, assets)
        , audio(*audioBackend, assets)


        , animation(assets)
        , persistence(std::make_unique<subsystems::JsonSaveStrategy>(), *paths, componentRegistry)
        , debug(core::createDebugUi(config.debugBackend, renderer->getNativeHandles(), *inputSource),
                input,
                config.debugToggleKey)
        , sceneManager(eventBus)
        , phases(sceneManager, input, physics, animation, audio, render, ai, ui, debug, editor)
        , gameLoop(phases, clock, config.targetFrameRate)
    {
        bindInputFacade(input);
        bindPersistenceFacade(persistence);
        bindAssetsFacade(assets);
        bindAudio(audio);
        bindTweenFacade(animation);

        const Size size = window->getSize();

        std::cout << "[Engine] Venster aangemaakt: '" << window->getTitle() << "' " << size.width << "x" << size.height
                  << '\n';
    }

    EngineImpl::~EngineImpl()
    {
        unbindAudio();
        unbindAssetsFacade();
        unbindPersistenceFacade();
        unbindInputFacade();
        unbindTweenFacade();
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

    subsystems::AISubsystem& EngineImpl::getAISubsystem() noexcept
    {
        return ai;
    }
} // namespace engine
