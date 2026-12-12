#pragma once

#include "SpriteSheet.h"
#include "utils/Rect.h"

#include <cstddef>
#include <string>

namespace engine::subsystems::assets
{
    // Een animatie. Deze bevat een SpriteSheet waar alle frames op staan.
    // De animatie kan eenmalig zijn of een loop.
    // Via `getFrameRect()` kan gegevens van een frame worden opgehaald en via `getFrame()` het frame zelf.
    class AnimationClip
    {
    public:
        AnimationClip(std::string name,
                      SpriteSheet spriteSheet,
                      std::size_t startFrame,
                      std::size_t frameCount,
                      float frameDuration,
                      bool loop);

        // Haalt het frame op op dit tijdstip in de animatie
        [[nodiscard]] std::size_t getFrame(float elapsedSeconds) const;
        // Haalt de gegevens op van een frame in de SpriteSheet
        [[nodiscard]] Rect getFrameRect(std::size_t frameIndex) const;

        [[nodiscard]] bool isLooping() const noexcept;
        [[nodiscard]] TextureHandle getTexture() const noexcept;
        [[nodiscard]] float getDuration() const noexcept;
        // Checkt of de animatie klaar is. Dan kan er een nieuwe actie worden uitgevoerd
        [[nodiscard]] bool isFinished(float elapsedSeconds) const;

        [[nodiscard]] std::string getName() const;
        [[nodiscard]] std::size_t getFrameCount() const noexcept;
        [[nodiscard]] float getFrameDuration() const noexcept;

    private:
        std::string name;
        SpriteSheet spriteSheet;
        std::size_t startFrame;
        std::size_t frameCount;
        float frameDuration;
        bool loop;
    };
} // namespace engine::subsystems::assets
