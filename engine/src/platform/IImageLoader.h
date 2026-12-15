#pragma once

#include "platform/ImageData.h"

#include <string>

namespace engine::platform
{
    class IImageLoader
    {
    public:
        virtual ~IImageLoader() = default;

        [[nodiscard]] virtual ImageData loadImage(const std::string& path) const = 0;
    };
} // namespace engine::platform
