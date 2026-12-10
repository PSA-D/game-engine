#pragma once

#include "platform/IImageLoader.h"

namespace engine::backends
{
    class SDL3ImageLoader final : public platform::IImageLoader
    {
    public:
        [[nodiscard]] ImageData loadImage(const std::string& path) const override;
    };
} // namespace engine::backends
