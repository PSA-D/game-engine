#include "backends/sdl3/SDL3PlatformPaths.h"

namespace engine::backends
{
    std::filesystem::path SDL3PlatformPaths::getAssetRoot() const
    {
        return "assets";
    }

    std::filesystem::path SDL3PlatformPaths::getUserDataPath() const
    {
        return "userdata";
    }
} // namespace engine::backends
