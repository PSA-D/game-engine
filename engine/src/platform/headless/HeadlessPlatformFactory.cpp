#include "platform/headless/HeadlessPlatformFactory.h"

#include "platform/headless/HeadlessInputSource.h"
#include "platform/headless/HeadlessWindow.h"

namespace engine::platform
{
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
} // namespace engine::platform
