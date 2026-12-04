#pragma once

namespace engine::platform
{
    class IAudioClip
    {
    public:
        virtual ~IAudioClip() = default;

        [[nodiscard]] virtual float getDuration() const noexcept = 0;
    };
} // namespace engine::platform
