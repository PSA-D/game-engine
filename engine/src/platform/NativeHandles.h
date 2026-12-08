#pragma once

namespace engine::platform
{
    struct NativeHandles
    {
        void* window{nullptr};
        void* renderer{nullptr};
    };
} // namespace engine::platform
