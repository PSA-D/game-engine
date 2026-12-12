#pragma once

#include "AssetHandles.h"
#include "Component.h"
#include "utils/Color.h"
#include "utils/Rect.h"
#include "utils/Vector2.h"

namespace engine
{
    struct SpriteDrawParams
    {
        Rect destRect{};
        Rect sourceRect{};
        float rotation{0.0F};
        bool flipX{false};
        bool flipY{false};
        Vector2 pivot{0.5F, 0.5F};
        Color tint{255, 255, 255, 255};
        float pixelsPerUnit{100.0F};
        int sortingLayer{0};
        int orderInLayer{0};
    };

    class SpriteRenderer final : public Component
    {
    public:
        SpriteRenderer(GameObject& owner, TextureHandle texture, SpriteDrawParams params = {}) noexcept;

        void setTextureHandle(TextureHandle textureHandle) noexcept;
        [[nodiscard]] TextureHandle getTextureHandle() const noexcept;

        void setSourceRect(Rect rect) noexcept;

        [[nodiscard]] const SpriteDrawParams& getDrawParams() const noexcept;
        void setDrawParams(const SpriteDrawParams& params) noexcept;

    private:
        TextureHandle texture;
        SpriteDrawParams params;
    };
} // namespace engine
