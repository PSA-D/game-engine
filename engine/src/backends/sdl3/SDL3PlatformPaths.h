#pragma once

#include "platform/IPlatformPaths.h"

namespace engine::backends
{
    class SDL3PlatformPaths : public platform::IPlatformPaths
    {
    public:
        [[nodiscard]] std::filesystem::path getAssetRoot() const override;
        [[nodiscard]] std::filesystem::path getUserDataPath() const override;
    };
} // namespace engine::backends
