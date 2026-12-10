#include "platform/headless/HeadlessPlatformFactory.h"

#include "backends/null/NullRenderer.h"
#include "platform/headless/HeadlessInputSource.h"
#include "platform/headless/HeadlessWindow.h"
#include "platform/headless/NullAudioBackend.h"
#include "platform/headless/NullRenderer.h"

#include <stdexcept>

namespace engine::platform
{
    namespace
    {
        class HeadlessImageLoader final : public IImageLoader
        {
        public:
            [[nodiscard]] ImageData loadImage(const std::string&) const override
            {
                throw std::runtime_error("File image loading is not available in the headless platform");
            }
        };
    } // namespace

    std::unique_ptr<IWindow> HeadlessPlatformFactory::createWindow(const WindowConfig& config)
    {
        return std::make_unique<HeadlessWindow>(config);
    }

    std::unique_ptr<IInputSource> HeadlessPlatformFactory::createInputSource(IWindow& /*window*/)
    {
        return std::make_unique<HeadlessInputSource>();
    }

    class HeadlessPlatformPaths final : public IPlatformPaths
    {
    public:
        [[nodiscard]] std::filesystem::path getAssetRoot() const override
        {
            return "assets";
        }

        [[nodiscard]] std::filesystem::path getUserDataPath() const override
        {
            return "userdata";
        }
    };

    std::unique_ptr<IPlatformPaths> HeadlessPlatformFactory::createPlatformPaths()
    {
        return std::make_unique<HeadlessPlatformPaths>();
    }

    std::unique_ptr<IRenderer> HeadlessPlatformFactory::createRenderer(IWindow&)
    {
        return std::make_unique<NullRenderer>();
    }

    std::unique_ptr<IAudioBackend> HeadlessPlatformFactory::createAudioBackend()
    {
        return std::make_unique<NullAudioBackend>();
    }

    std::unique_ptr<IImageLoader> HeadlessPlatformFactory::createImageLoader()
    {
        return std::make_unique<HeadlessImageLoader>();
    }
} // namespace engine::platform
