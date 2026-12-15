#pragma once

#include "platform/IPlatformFactory.h"

namespace engine::platform
{
    // Factory zonder echt platform. Maakt onderdelen die niets tonen en niets afspelen.
    class HeadlessPlatformFactory final : public IPlatformFactory
    {
    public:
        [[nodiscard]] std::unique_ptr<IWindow> createWindow(const WindowConfig& config) override;
        [[nodiscard]] std::unique_ptr<IInputSource> createInputSource(IWindow& window) override;
        [[nodiscard]] std::unique_ptr<IPlatformPaths> createPlatformPaths() override;
        [[nodiscard]] std::unique_ptr<IRenderer> createRenderer(IWindow& window) override;
        [[nodiscard]] std::unique_ptr<IAudioBackend> createAudioBackend() override;
        [[nodiscard]] std::unique_ptr<IImageLoader> createImageLoader() override;
    };
} // namespace engine::platform
