#pragma once


#include "IAudioBackend.h"
#include "IPlatformPaths.h"
#include "IRenderer.h"
#include "platform/IImageLoader.h"
#include "platform/IInputSource.h"
#include "platform/IWindow.h"
#include "platform/WindowConfig.h"

#include <memory>

namespace engine::platform
{
    // Maakt de platformonderdelen van één backend (SDL3 of Headless).
    // De composition root kiest welke factory er gebruikt wordt; verder kent niemand de backend.
    //
    // Eigenaarschap en levensduur:
    // - Alles komt terug als unique_ptr: de aanroeper bezit het resultaat.
    // - De factory moet langer leven dan alles wat hij heeft aangemaakt
    //   (de SDL3-factory roept in zijn destructor SDL_Quit() aan).
    // - Een create...(IWindow&) accepteert alleen een window dat door DEZE factory is gemaakt.
    //
    // Platformdiensten worden door de factory gemaakt en leven langer dan alle gebruikers ervan.
    class IPlatformFactory
    {
    public:
        IPlatformFactory() = default;
        virtual ~IPlatformFactory() = default;

        IPlatformFactory(const IPlatformFactory&) = delete;
        auto operator=(const IPlatformFactory&) -> IPlatformFactory& = delete;
        IPlatformFactory(IPlatformFactory&&) = delete;
        auto operator=(IPlatformFactory&&) -> IPlatformFactory& = delete;

        [[nodiscard]] virtual std::unique_ptr<IWindow> createWindow(const WindowConfig& config) = 0;

        // Maakt de bron van input-events voor dit venster. Het window moet langer leven dan de input source.
        [[nodiscard]] virtual std::unique_ptr<IInputSource> createInputSource(IWindow& window) = 0;
        [[nodiscard]] virtual std::unique_ptr<IPlatformPaths> createPlatformPaths() = 0;
        [[nodiscard]] virtual std::unique_ptr<IRenderer> createRenderer(IWindow& window) = 0;
        [[nodiscard]] virtual std::unique_ptr<IAudioBackend> createAudioBackend() = 0;
        [[nodiscard]] virtual std::unique_ptr<IImageLoader> createImageLoader() = 0;
    };
} // namespace engine::platform
