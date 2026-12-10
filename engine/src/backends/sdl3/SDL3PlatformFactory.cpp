#include "backends/sdl3/SDL3PlatformFactory.h"

#include "backends/sdl3/SDL3ImageLoader.h"
#include "backends/sdl3/SDL3InputSource.h"
#include "backends/sdl3/SDL3MixerAudio.h"
#include "backends/sdl3/SDL3PlatformPaths.h"
#include "backends/sdl3/SDL3Renderer.h"
#include "backends/sdl3/SDL3Window.h"

#include <SDL3/SDL.h>
#include <stdexcept>
#include <string>

namespace engine::backends
{
    SDL3PlatformFactory::SDL3PlatformFactory()
    {
        if (!SDL_Init(SDL_INIT_VIDEO))
            throw std::runtime_error(std::string{"SDL_Init mislukt: "} + SDL_GetError());
    }

    SDL3PlatformFactory::~SDL3PlatformFactory()
    {
        SDL_Quit();
    }

    std::unique_ptr<platform::IWindow> SDL3PlatformFactory::createWindow(const platform::WindowConfig& config)
    {
        return std::make_unique<SDL3Window>(config);
    }

    std::unique_ptr<platform::IInputSource> SDL3PlatformFactory::createInputSource(platform::IWindow& window)
    {
        return std::make_unique<SDL3InputSource>(window);
    }

    std::unique_ptr<platform::IPlatformPaths> SDL3PlatformFactory::createPlatformPaths()
    {
        return std::make_unique<SDL3PlatformPaths>();
    }

    std::unique_ptr<platform::IRenderer> SDL3PlatformFactory::createRenderer(platform::IWindow& window)
    {
        auto* sdlWindow = dynamic_cast<SDL3Window*>(&window);
        if (sdlWindow == nullptr)
        {
            throw std::invalid_argument("SDL3PlatformFactory requires an SDL3Window");
        }

        return std::make_unique<SDL3Renderer>(sdlWindow->getNativeHandle(), sdlWindow->getConfig().vsync);
    }

    std::unique_ptr<platform::IAudioBackend> SDL3PlatformFactory::createAudioBackend()
    {
        return std::make_unique<SDL3MixerAudio>();
    }

    std::unique_ptr<platform::IImageLoader> SDL3PlatformFactory::createImageLoader()
    {
        return std::make_unique<SDL3ImageLoader>();
    }
} // namespace engine::backends
