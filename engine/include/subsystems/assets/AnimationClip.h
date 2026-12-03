#pragma once

#include "subsystems/assets/SpriteSheet.h"

#include <cstddef>
#include <string>

namespace engine::subsystems::assets
{
    class AnimationClip
    {
    public:
        AnimationClip(std::string name,
                      SpriteSheet spriteSheet,
                      std::size_t startFrame,
                      std::size_t frameCount,
                      float frameDuration,
                      bool loop);

        [[nodiscard]] const std::string& getName() const noexcept;
        [[nodiscard]] std::size_t getFrame(float elapsedSeconds) const;
        [[nodiscard]] Rect getFrameRect(std::size_t frameIndex) const;
        [[nodiscard]] std::size_t getFrameCount() const noexcept;
        [[nodiscard]] float getFrameDuration() const noexcept;
        [[nodiscard]] bool isLooping() const noexcept;
        [[nodiscard]] TextureHandle getTexture() const noexcept;

    private:
        std::string name;
        SpriteSheet spriteSheet;
        std::size_t startFrame;
        std::size_t frameCount;
        float frameDuration;
        bool loop;
    };
} // namespace engine::subsystems::assets
